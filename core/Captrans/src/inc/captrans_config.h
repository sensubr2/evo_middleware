/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _CAPTRANS_CONFIG_H_
#define _CAPTRANS_CONFIG_H_

#include <semaphore.h>
#include "clocksync.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "httpserver_types.h"
#include "captrans_private_common.h"


/* CAPTRANS config */
extern uint32_t captrans_pool_size;             /* Size for memory pool - MEMMAN does not yet support growable pools */
extern uint32_t captrans_packet_sync_count;     /* Number of consecutive packets needed to establish synchronisation */
extern uint32_t captrans_num_candidates;        /* Maximum number of concurrent candidates during packet syncing */
extern uint32_t captrans_num_captrans_jobs;     /* Maximum number of concurrent decoding jobs of all types */
extern uint32_t captrans_num_deliver_jobs;      /* Maximum number of concurrently delivered jobs of all types */
extern uint32_t captrans_driver_ht_txt;         /* High threshold value for drivers buffer for a teletext job */
extern uint32_t captrans_driver_buf_txt;        /* Buffer size used by drivers for a teletext job */
extern uint32_t captrans_incoming_buf_txt;      /* Buffer size used for receiving incoming data for a teletext job */
extern uint32_t captrans_incoming_res_txt;      /* Portion of teletext job incoming buffer reserved to handle packet wraparound */
extern uint32_t captrans_driver_ht_subs;        /* High threshold value for drivers buffer for a DVB subtitles job */
extern uint32_t captrans_driver_buf_subs;       /* Buffer size used by drivers for a DVB subtitles job */
extern uint32_t captrans_incoming_buf_subs;     /* Buffer size used for receiving incoming data for a DVB subtitles job */
extern uint32_t captrans_incoming_res_subs;     /* Portion of DVB subtitles job incoming buffer reserved to handle packet wraparound */
extern uint32_t captrans_incoming_buf_file;     /* Buffer size used for receiving incoming data for a subtitle file job */
extern uint32_t captrans_incoming_res_file;     /* Portion of subtitle file job incoming buffer reserved to handle packet wraparound */
extern uint32_t captrans_num_stc_packets;       /* Maximum number of STC packets expected in buffer */
extern uint32_t captrans_max_latency_ms;        /* Maximum latency before a cue must be sent */
extern uint32_t captrans_stc_delay;             /* Average delay input ms, caused by buffer sizes, that data can be stored
                                            before start decoding, converted to stc units for use */
extern uint32_t captrans_pending_max_ttl;       /* Maximum time for a pending transcoding request to be held for (ms) */
extern uint32_t captrans_pending_ttl_period;    /* Period at which to check for TTL expiring for pending requests */
extern uint32_t captrans_pts_drift_limit;       /* Maximum PTS drift allowed before discontinuity is assumed */

extern char captrans_transcode_caption_uri_path[HTTPSERVER_URI_MAX_SIZE];    /* transcoding caption uri path prefix */
extern uint32_t captrans_transcode_caption_port_number;                      /* transcoding caption port number */

extern char    captrans_transfer_caption_uri_path[HTTPSERVER_URI_MAX_SIZE];    /*caption file transfer uri path prefix*/
extern uint32_t captrans_transfer_caption_port_number;                         /*caption file transfer port number*/
extern uint32_t    captrans_transfer_chunk_size;                               /*caption file transfer chunck size*/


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
SYSTEM_STATUS CAPTRANS_CONFIG_Init(void);

uint32_t CAPTRANS_CONFIG_GetMaxEsDecoder();

uint32_t CAPTRANS_CONFIG_GetMaxMediaConnections();


#endif /* _CAPTRANS_CONFIG_H_ */

