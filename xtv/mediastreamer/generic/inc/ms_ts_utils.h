/* 
   Copyright (c) Cisco Video Technologi Pvt  Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_pes_utils ms_pes_utils
 * @{
 */
/**
 * 
 * @file   ms_pes_utils.h
 * @author ashok jain
 * @date   Wed July 8 12:20:24 2016
 * 
 * @brief  
 * 
 * 
/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup ms_pes_utils
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ms_port.h"
#include "ms_utils.hpp"
#include "ms_pes_utils.h"

/* define the maximum PAT and PMT buffer sizes we expect to handle */
#define PAT_PMT_BUFFER_MAX_SIZE (3*188)

#define MAX_USER_CONTENT_COMPONENTS (20)

#define PMT_LOGGING 0

#define PMT_SECTION_OFFSET (5) /*when there is no adaptation field. */

typedef struct _MS_ALTERNATE_AUDIO_DETAIL
{
    uint32_t selection_properties;   /*A bitmask representing the selection properties as advertised in the ABR metadata, should used ABR_MEDIA_SELECTION_FLAGS (@see abr_selection_bits).*/
    uint16_t stream_id;	   /*Unique Id stream Identifier*/   
    uint32_t dummy_audio_pid; /* Audio Pid genereated during stream referesh all back*/
    char lang[4] ;			 /* language of the stream in ISO 639-3 format, null terminated. If too small, byte 0 will be null terminated and _extendedLang will be used.*/
    uint8_t dvb_stream_type;  /* 8 bit value correspondig to the encoding type */
}MS_ALTERNATE_AUDIO_DETAIL;

typedef struct _MS_ALTERNATE_AUDIO_INFO
{
    MS_ALTERNATE_AUDIO_DETAIL audio_detail[MAX_USER_CONTENT_COMPONENTS];
    XULONG num_components;
}MS_ALTERNATE_AUDIO_INFO;

typedef enum _TS_PACKETIZATION_OP_TYPE
{
    E_TS_PACKETIZATION_OP_MAKE_TS
}TS_PACKETIZATION_OP_TYPE;

typedef struct {
    uint32_t audio_pid;
    uint32_t audio_stream_type;
    char audio_language[100];
} audio_es;

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS 
typedef struct {
    uint32_t pmt_pid;
    uint32_t program_num;
    uint32_t pmt_version;
    uint32_t section_len;
    uint32_t num_audio_langs;
    uint32_t num_components;
    uint32_t video_pid;
    uint32_t video_stream_type;
    uint32_t pcr_pid;
    audio_es audio_streams[5];
    uint8_t crc[4];
    uint8_t adaptation_field_length;
}pmt_info;

typedef struct {
    uint32_t audio_hw_tpid;
    uint32_t video_hw_tpid;
    pmt_info first_pmt;
    bool is_first_pmt_raised;
} dmx_info;

typedef struct {
    uint32_t from_pid; /* the input pid which should be changed  */
    uint32_t to_pid; /* input pid will be changed to this pid  */
    bool remap_this_pid; /* flag which marks whether this PID needs remapping, 
                            this is useful when there's an array of remapped_pid and not every PID in the array needs to re-mapped at same time  */
} remapped_pid;

enum PID_REMAP_INDEX 
{
    REMAP_PID_TYPE_AUDIO = 0,
    REMAP_PID_TYPE_VIDEO = 1,
    REMAP_PID_TYPE_LAST = 2
};
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */

PUBFUNC int MSTSUTILS_TSPacketizer( char *buff, int length,  char *buffOut,bool isFirstPac,uint16_t pid_used);

PUBFUNC XULONG MSTSUTILS_ProcessBuffer(char *buffIn, int lengthIn, int64_t ptsIn, char *buffOut, uint16_t pid_used,XBOOL pts_needed, XBOOL is_secure);

PUBFUNC XULONG MSTSUTILS_RestampAllPidsInTs(char *p_ts_data, uint32_t data_length, uint16_t restamp_pid);

PUBFUNC void MSTSUTILS_AddAltAudioToPMT( char *p_pmt, int pmt_length, MS_ALTERNATE_AUDIO_INFO *alt_audio );

PUBFUNC const char* MSTSUTILS_TSPacketizationOperationToString(_in_ TS_PACKETIZATION_OP_TYPE op);

PUBFUNC MS_COMPONENT_ENCODING_TYPE MSTSUTILS_CodecValueToMsStreamType(const char *codec_value);
PUBFUNC uint8_t MSTSUTILS_MsStreamTypeToDVBStreamType(MS_COMPONENT_ENCODING_TYPE ms_stream_type);

#ifdef MS_RESTAMP_PID_IN_TS_FOR_HLS 
PUBFUNC void MSTSUTILS_RestampRemappedPidsInTs(char *p_ts_data, uint32_t data_length, remapped_pid *ts_remap_info);

PUBFUNC void MSTSUTILS_ParsePMT(char *p_pmt, pmt_info *p_parsed_pmt);
#endif /* MS_RESTAMP_PID_IN_TS_FOR_HLS */
