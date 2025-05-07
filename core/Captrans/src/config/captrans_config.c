/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * CAPTRANS Common functions
 */
#include <string.h>
#include "stdint.h"
#include <nds/xstd.h>
#include "systemitc_api.h"
#include "systemalarm.h"
#include "memman_api.h"
#include "diag_log.h"
#include "diag_config.h"
#include "systemlocator.h"
#include "systemconfig.h"

#include "captrans_private_common.h"
#include "captrans_config.h"

#define CAPTRANS_STC_PER_MILLI  90U

/* CAPTRANS config */
uint32_t captrans_pool_size;             /* Size for memory pool - MEMMAN does not yet support growable pools */
uint32_t captrans_packet_sync_count;     /* Number of consecutive packets needed to establish synchronisation */
uint32_t captrans_num_candidates;        /* Maximum number of concurrent candidates during packet syncing */
uint32_t captrans_num_captrans_jobs;     /* Maximum number of concurrent decoding jobs of all types */
uint32_t captrans_num_deliver_jobs;      /* Maximum number of concurrently delivered jobs of all types */
uint32_t captrans_driver_ht_txt;         /* High threshold value for drivers buffer for a teletext job */
uint32_t captrans_driver_buf_txt;        /* Buffer size used by drivers for a teletext job */
uint32_t captrans_incoming_buf_txt;      /* Buffer size used for receiving incoming data for a teletext job */
uint32_t captrans_incoming_res_txt;      /* Portion of teletext job incoming buffer reserved to handle packet wraparound */
uint32_t captrans_driver_ht_subs;        /* High threshold value for drivers buffer for a DVB subtitles job */
uint32_t captrans_driver_buf_subs;       /* Buffer size used by drivers for a DVB subtitles job */
uint32_t captrans_incoming_buf_subs;     /* Buffer size used for receiving incoming data for a DVB subtitles job */
uint32_t captrans_incoming_res_subs;     /* Portion of DVB subtitles job incoming buffer reserved to handle packet wraparound */
uint32_t captrans_incoming_buf_file;     /* Buffer size used for receiving incoming data for a subtitle file job */
uint32_t captrans_incoming_res_file;     /* Portion of subtitle file job incoming buffer reserved to handle packet wraparound */
uint32_t captrans_num_stc_packets;       /* Maximum number of STC packets expected in buffer */
uint32_t captrans_max_latency_ms;        /* Maximum latency before a cue must be sent */
uint32_t captrans_stc_delay;             /* Average delay input ms, caused by buffer sizes, that data can be stored
                                            before start decoding, converted to stc units for use */
uint32_t captrans_pending_max_ttl;       /* Maximum time for a pending transcoding request to be held for (ms) */
uint32_t captrans_pending_ttl_period;    /* Period at which to check for TTL expiring for pending requests */
uint32_t captrans_pts_drift_limit;       /* Maximum PTS drift allowed before discontinuity is assumed */

char captrans_transcode_caption_uri_path[HTTPSERVER_URI_MAX_SIZE];    /* transcoding caption uri path prefix */
uint32_t captrans_transcode_caption_port_number;                      /* transcoding caption port number */

char    captrans_transfer_caption_uri_path[HTTPSERVER_URI_MAX_SIZE];    /*caption file transfer uri path prefix*/
uint32_t captrans_transfer_caption_port_number;                         /*caption file transfer port number*/
uint32_t    captrans_transfer_chunk_size;                               /*caption file transfer chunck size*/


#define CAPTRANS_MAX_CONFIG_FIELD_LENGTH   (32)

typedef struct
{
    char section[CAPTRANS_MAX_CONFIG_FIELD_LENGTH];
    char keyword[CAPTRANS_MAX_CONFIG_FIELD_LENGTH];
    uint32_t *value;
} CAPTRANS_CONFIG_ELEMENT;

static CAPTRANS_CONFIG_ELEMENT config_element[] =
{
    {"MemoryPool",      "captrans_pool_size",               &captrans_pool_size},
    {"SyncCount",       "packet_sync_count",                &captrans_packet_sync_count},
    {"ArraySizes",      "num_candidates",                   &captrans_num_candidates},
    {"ArraySizes",      "num_captrans_jobs",                &captrans_num_captrans_jobs},
    {"ArraySizes",      "num_deliver_jobs",                 &captrans_num_deliver_jobs},
    {"ArraySizes",      "num_stc_packets",                  &captrans_num_stc_packets},
    {"BufferSizes",     "driver_ht_txt",                    &captrans_driver_ht_txt},
    {"BufferSizes",     "driver_buf_txt",                   &captrans_driver_buf_txt},
    {"BufferSizes",     "incoming_buf_txt",                 &captrans_incoming_buf_txt},
    {"BufferSizes",     "incoming_res_txt",                 &captrans_incoming_res_txt},
    {"BufferSizes",     "driver_ht_subs",                   &captrans_driver_ht_subs},
    {"BufferSizes",     "driver_buf_subs",                  &captrans_driver_buf_subs},
    {"BufferSizes",     "incoming_buf_subs",                &captrans_incoming_buf_subs},
    {"BufferSizes",     "incoming_res_subs",                &captrans_incoming_res_subs},
    {"BufferSizes",     "incoming_buf_file",                &captrans_incoming_buf_file},
    {"BufferSizes",     "incoming_res_file",                &captrans_incoming_res_file},
    {"TRANSCODING",     "max_latency_ms",                   &captrans_max_latency_ms},
    {"TRANSCODING",     "no_pts_delay_time",                &captrans_stc_delay},
    {"TRANSCODING",     "pending_max_ttl",                  &captrans_pending_max_ttl},
    {"TRANSCODING",     "pending_ttl_period",               &captrans_pending_ttl_period},
    {"TRANSCODING",     "pts_drift_limit",                  &captrans_pts_drift_limit},
    {"End",             "End",                              NULL}
};


/*===========================================================================*/
/**  @brief Reads the CAPTRANS configuration parameters from the "captrans.cfg"
  *  configuration file. The required section names and keyword names are
  *  listed in the config_element array along with the name of each variable
  *  that the data must be read into.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The assorted configuration variables will have been initialised.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONFIG_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    SYSTEMCONFIG_HANDLE handle;
    uint32_t i;
    uint32_t string_len;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONFIG_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    l_status |= SYSTEMCONFIG_OpenFile("captrans.cfg", &handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to open captrans.cfg"));
    }

    i = 0U;
    while (config_element[i].value != NULL)
    {
        l_status |= SYSTEMCONFIG_GetIntegerValue(handle,
                                         config_element[i].section,
                                         config_element[i].keyword,
                                         config_element[i].value);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find %s", config_element[i].keyword));
        }
        i++;
    }

    captrans_stc_delay *= CAPTRANS_STC_PER_MILLI; /* convert to stc units  */

    l_status |= SYSTEMCONFIG_CloseFile(handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to close captrans.cfg"));
    }

    l_status |= SYSTEMCONFIG_OpenFile("systemcommon.cfg", &handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to open systemcommon.cfg"));
    }
    string_len = (uint32_t)sizeof(captrans_transcode_caption_uri_path)-1U;
    l_status |= SYSTEMCONFIG_GetStringValue(handle,
                                             "TRANSCODING",
                                             "TRANSCODE_CAPTION_URI_PATH",
                                             &string_len,
                                             captrans_transcode_caption_uri_path);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find TRANSCODE_CAPTION_URI_PATH"));
    }

    l_status |= SYSTEMCONFIG_GetIntegerValue(handle,
                                             "TRANSCODING",
                                             "TRANSCODE_CAPTION_PORT_NUMBER",
                                             &captrans_transcode_caption_port_number);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find TRANSCODE_CAPTION_PORT_NUMBER"));
    }

    string_len = (uint32_t)sizeof(captrans_transfer_caption_uri_path)-1U;
    l_status |= SYSTEMCONFIG_GetStringValue(handle,
                                         "TRANSFER",
                                         "TRANSFER_CAPTION_URI_PATH",
                                         &string_len,
                                         captrans_transfer_caption_uri_path);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find TRANSFER_CAPTION_URI_PATH"));
    }
    l_status |= SYSTEMCONFIG_GetIntegerValue(handle,
                                             "TRANSFER",
                                             "TRANSFER_CAPTION_PORT_NUMBER",
                                             &captrans_transfer_caption_port_number);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find TRANSFER_CAPTION_PORT_NUMBER"));
    }
    l_status |= SYSTEMCONFIG_GetIntegerValue(handle,
                                             "TRANSFER",
                                             "TRANSFER_CHUNK_SIZE",
                                             &captrans_transfer_chunk_size);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to find TRANSFER_CHUNK_SIZE"));
    }




    l_status |= SYSTEMCONFIG_CloseFile(handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to close systemcommon.cfg"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return (status);
}


