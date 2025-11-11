#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "settings.h"
#include "protocol.h"
#include "monitor.h"
#include "dictionary.h"

extern ccl_platform_t *gPlatformIf;

#define IS_EMPTY(s) ((s) == NULL || s[0] == '\0')

// #define CCL_MAX_IID_LENGTH 64


#ifndef BUILD_APP_ONLY
static void compose_mandatory_fields(ccl_dictionary_t *cws, ccl_session_t *session, int session_flag)
{
    void *value;

    /* protocolVersion*/
    value = (void *) gProtocol->version;
    ccl_dictionary_tput(cws, "pver", value, CCL_DICT_TYPE_STRING);

    /* type */
    value = (void *) "CwsSessionHb";
    ccl_dictionary_tput(cws, "t", value, CCL_DICT_TYPE_STRING);

    /* customerId */
    value = (void *) gCustomerKey;
    ccl_dictionary_tput(cws, "cid", value, CCL_DICT_TYPE_STRING);

    /* cliendId */
    value = (void *) (gClientId[0] ? gClientId : "0");
    ccl_dictionary_tput(cws, "clid", value, CCL_DICT_TYPE_STRING);

    /* instanceId*/
    value = CCL_NUMBER_TO_POINTER(gPlayerInstanceId);
    ccl_dictionary_tput(cws, "iid", value, CCL_DICT_TYPE_NUMBER);

    /* sessionId */
    value = CCL_NUMBER_TO_POINTER(session->session_id);
    ccl_dictionary_tput(cws, "sid", value, CCL_DICT_TYPE_NUMBER);

    /* sessionTimeMS */
    if (gPlatformIf->epoch_time_ms) {
        value = CCL_NUMBER_TO_POINTER(gPlatformIf->epoch_time_ms() - session->starttime);
        ccl_dictionary_tput(cws, "st", value, CCL_DICT_TYPE_NUMBER);
    }

    /* seqNumber */
    value = CCL_NUMBER_TO_POINTER(session->heartbeat_number++);
    ccl_dictionary_tput(cws, "seq", value, CCL_DICT_TYPE_NUMBER);


    /* sesssionStartTime */
    {
      double sst = (double) session->starttime;
      ccl_dictionary_tput(cws, "sst", &sst, CCL_DICT_TYPE_REAL);
    }

    /* session_flags */
    value = CCL_NUMBER_TO_POINTER(session_flag);
    ccl_dictionary_tput(cws, "sf", value, CCL_DICT_TYPE_NUMBER);

    /* clientVersion */
    value = (void *) CCL_VERSION;
    ccl_dictionary_tput(cws, "clv", value, CCL_DICT_TYPE_STRING);

    /* caps */
    ccl_dictionary_tput(cws, "caps", 0, CCL_DICT_TYPE_NUMBER);
}

static void compose_optional_fields(ccl_dictionary_t *cws, ccl_session_t *session, int session_flag)
{
    const ccl_player_t *pif;
    ccl_dictionary_t **events;
    ccl_dictionary_t *platform_metaData;
    char **logs;
    int fw_updated, fwv_updated;

    /* Check for invalid session */
    if (NULL == session) {
        return;
    }

    (void) (session_flag);

    /* isAdVideo */
    if(session->session_type == CCL_SESSION_AD) {
        ccl_dictionary_tput(cws, "ad", CCL_NUMBER_TO_POINTER(1), CCL_DICT_TYPE_BOOL);
    } else {
        ccl_dictionary_tput(cws, "ad", CCL_NUMBER_TO_POINTER(0), CCL_DICT_TYPE_BOOL);
    }

    /* Events */
    events = ccl_session_flush_event_queue(session);
    if (events != NULL) {
        ccl_dictionary_tput(cws, "evs", (void *) events, CCL_DICT_TYPE_DICTIONARY|CCL_DICT_TYPE_ARRAY);
        gPlatformIf->mem_free(events);
    }

    /* tags */
    if (session->tags) {
        ccl_dictionary_t *d = ccl_dictionary_duplicate(session->tags);
        ccl_dictionary_tput(cws, "tags", (void *) d, CCL_DICT_TYPE_DICTIONARY);
    }

    /* viewerId */
    if (session->viewer_id) {
        ccl_dictionary_tput(cws, "vid", (void *) session->viewer_id, CCL_DICT_TYPE_STRING);
    }

    pif = session->monitor ? session->monitor->pif : NULL;

    // framework
    fw_updated = 0;
    if (pif != NULL && pif->get_player_type != NULL) {
        const char *str = pif->get_player_type(session->monitor->data);
        if (str != NULL && *str != 0) {
            ccl_dictionary_tput(cws, "fw", (void *) str, CCL_DICT_TYPE_STRING);
            ccl_strncpy(gProtocol->platform_metadata->framework_name,
                        CCL_MAX_PLATFORM_METADATA_LENGTH, str, strlen(str));
            fw_updated = 1;
        }
    }
    // If application doesn't provide framework name then use the stored value
    if (pif != NULL && fw_updated == 0 && gProtocol->platform_metadata->framework_name[0]) {
        ccl_dictionary_put(cws, "fw", gProtocol->platform_metadata->framework_name);
    }

    /* frameworkVersion */
    fwv_updated = 0;
    if (pif != NULL && pif->get_player_version != NULL) {
        const char *str = pif->get_player_version(session->monitor->data);
        if (str != NULL && *str != 0) {
            ccl_dictionary_tput(cws, "fwv", (void *) str, CCL_DICT_TYPE_STRING);
            ccl_strncpy(gProtocol->platform_metadata->framework_version,
                        CCL_MAX_PLATFORM_METADATA_LENGTH, str, strlen(str));
            fwv_updated = 1;
        }
        }
    /* If application doesn't provide framework version then use the stored value */
    if (pif != NULL && fwv_updated == 0 && gProtocol->platform_metadata->framework_version[0]) {
        ccl_dictionary_put(cws, "fwv", gProtocol->platform_metadata->framework_version);
    }

    /* platform */
    ccl_dictionary_tput(cws, "pt", (void *) CCL_PLATFORM, CCL_DICT_TYPE_STRING);

    /* Platform Metadata */
    platform_metaData = gProtocol->compose_platform_metadata();
    if (platform_metaData != NULL) {
        ccl_dictionary_tput(cws, "pm", platform_metaData, CCL_DICT_TYPE_DICTIONARY);
    }

    /* Logs */
    logs = ccl_session_flush_log_queue(session);
    if (logs != NULL) {
        int i;
        if (CCL_SESSION_GLOBAL_IPV4 != session->session_type &&
            CCL_SESSION_GLOBAL_IPV6 != session->session_type) {
            ccl_dictionary_tput(cws, "lg", logs, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_STRING);
        }
        for (i = 0; logs[i] != NULL; i++) {
            gPlatformIf->mem_free(logs[i]);
        }
        gPlatformIf->mem_free(logs);
    }

    /* sdk */
    ccl_dictionary_tput(cws, "sdk", CCL_NUMBER_TO_POINTER(1), CCL_DICT_TYPE_BOOL);

    /* buffer length */
    if (pif != NULL && pif->get_buffer_length != NULL) {
      int buffer_length = pif->get_buffer_length(session->monitor->data);
      if(buffer_length >= 0)
        ccl_dictionary_tput(cws, "bl", CCL_NUMBER_TO_POINTER(buffer_length), CCL_DICT_TYPE_NUMBER);
    }

    /* player head time */
    if (pif != NULL && pif->get_playhead_time != NULL) {
      int pht = pif->get_playhead_time(session->monitor->data);
      ccl_dictionary_tput(cws, "pht", CCL_NUMBER_TO_POINTER(pht), CCL_DICT_TYPE_NUMBER);
    }

    /* video width */
    if (session->video_width >= 0) {
        ccl_dictionary_tput(cws, "w", CCL_NUMBER_TO_POINTER(session->video_width), CCL_DICT_TYPE_NUMBER);
    }

    /* video height */
    if (session->video_height >= 0) {
        ccl_dictionary_tput(cws, "h", CCL_NUMBER_TO_POINTER(session->video_height), CCL_DICT_TYPE_NUMBER);
    }

    if (pGlobalMetadata->network_connection_type && CCL_SESSION_GLOBAL != session->session_type) {
        /* detected ssid */
        ccl_dictionary_tput(cws, "ct", pGlobalMetadata->network_connection_type, CCL_DICT_TYPE_STRING);
    }

    if (pGlobalMetadata->wifi_ssid && (CCL_SESSION_GLOBAL_IPV4 != session->session_type &&
                                        CCL_SESSION_GLOBAL_IPV6 != session->session_type)) {
        /* detected ssid */
        ccl_dictionary_tput(cws, "ssid", pGlobalMetadata->wifi_ssid, CCL_DICT_TYPE_STRING);
    }

    if (!ccl_session_is_global(session)) {
        double ss = (double) pGlobalMetadata->network_signal_strength;
        if(ss < DEFAULT_SIGNAL_STRENGTH)
            ccl_dictionary_tput(cws, "ss", &ss, CCL_DICT_TYPE_REAL);
    }

    if (pGlobalMetadata->wifi_link_encryption && !ccl_session_is_global(session)) {
        /* link encryption */
        ccl_dictionary_tput(cws, "le", pGlobalMetadata->wifi_link_encryption, CCL_DICT_TYPE_STRING);
    }
}

static void compose_video_session_required_fields(ccl_dictionary_t *cws, ccl_session_t *session, int session_flag)
{
    if (!(session_flag & CCL_CAPABILITY_VIDEO)) {
        return;
    }
    if (NULL == session ) {
        return;
    }
    /* Asset name is a mandatory field, so it shall always be present, */
    /* even when it is empty                                           */
    ccl_dictionary_tput(cws, "an", (void *) session->asset_name, CCL_DICT_TYPE_STRING);

    if (session->monitor != NULL) {
        /* playState, an integer code describing the state of the player */

        LOCK_MUTEX(session->monitor_lock);

        int ival = (int)session->monitor->current_state;
        ccl_dictionary_tput(cws, "ps", CCL_NUMBER_TO_POINTER(ival), CCL_DICT_TYPE_NUMBER);

        UNLOCK_MUTEX(session->monitor_lock);

        /* pauseJoin */
        ival = (session->monitor->ad_starttime > 0) ? 1 : 0;
        ccl_dictionary_tput(cws, "pj", CCL_NUMBER_TO_POINTER(ival), CCL_DICT_TYPE_BOOL);
    }
}

static void compose_video_session_optional_fields(ccl_dictionary_t *cws, ccl_session_t *session, int session_flag)
{
    if (!(session_flag & CCL_CAPABILITY_VIDEO)) {
        return;
    }

    if (NULL == session || NULL == session->monitor) {
        /* Validate session->monitor, and remove subsequent session->monitor checks */
        return;
    }

    /* resource, a string labeling the source of the current streaming video */
    if (session->monitor->resource) {
        ccl_dictionary_tput(cws, "rs", (void *) session->monitor->resource, CCL_DICT_TYPE_STRING);
    }

    /* cdnName, a string labeling the CDN currently in use */
    if (session->monitor->cdn) {
        ccl_dictionary_tput(cws, "cdn", (void *) session->monitor->cdn, CCL_DICT_TYPE_STRING);
    }

    /* contentLengthSec */
    if (session->content_length >= 0) {
        ccl_dictionary_tput(cws, "cl", CCL_NUMBER_TO_POINTER(session->content_length), CCL_DICT_TYPE_NUMBER);
    }
    /* playerName */
    if (session->player_name) {
        ccl_dictionary_tput(cws, "pn", (void *) session->player_name, CCL_DICT_TYPE_STRING);
    }

    /* bitrateKbps */
    if (session->monitor->bitrate != -1) {
        ccl_dictionary_tput(cws, "br", CCL_NUMBER_TO_POINTER(session->monitor->bitrate), CCL_DICT_TYPE_NUMBER);
    }
    
    /* average bitrate */
    if (session->monitor->average_bitrate != -1) {
        ccl_dictionary_tput(cws, "avgbr", CCL_NUMBER_TO_POINTER(session->monitor->average_bitrate), CCL_DICT_TYPE_NUMBER);
    }

    /* encodedFps */
    if (session->encoded_fps > 0) {
        ccl_dictionary_tput(cws, "efps", CCL_NUMBER_TO_POINTER(session->encoded_fps), CCL_DICT_TYPE_NUMBER);
    }

    LOCK_MUTEX(session->monitor_lock);

    /* averageFps */
    if (session->monitor->current_state == CCL_PLAYER_STATE_PLAYING) {
        int ival;

        session->monitor->total_framerate += session->monitor->pif->get_rendered_framerate(session->monitor->data);
        session->monitor->count_framerate++;
        ival = (int) (session->monitor->total_framerate / (double) session->monitor->count_framerate);
        if (ival > 0 && ival < 100) {
            // at most afps 100
            ccl_dictionary_tput(cws, "afps", CCL_NUMBER_TO_POINTER(ival), CCL_DICT_TYPE_NUMBER);
        }

        if ((session->monitor->total_framerate!=0.0) && (session->monitor->count_framerate!=0)) {
            ival = (int)session->monitor->total_framerate;
            ccl_dictionary_tput(cws, "rfpstot", CCL_NUMBER_TO_POINTER(ival), CCL_DICT_TYPE_NUMBER);
            ival = session->monitor->count_framerate;
            ccl_dictionary_tput(cws, "rfpscnt", CCL_NUMBER_TO_POINTER(ival), CCL_DICT_TYPE_NUMBER);
        }
    }

    UNLOCK_MUTEX(session->monitor_lock);

    /* streamUrl */
    if (session->stream_url) {
        ccl_dictionary_tput(cws, "url", (void *) session->stream_url, CCL_DICT_TYPE_STRING);
    }

    /* Subtitle Language  */
    if (session->subtitle_lang) {
	    ccl_dictionary_tput(cws, "sl", (void *) session->subtitle_lang, CCL_DICT_TYPE_STRING);
    }
    /* Caption Language*/
    if (session->caption_lang) {
	    ccl_dictionary_tput(cws, "cal", (void *) session->caption_lang, CCL_DICT_TYPE_STRING);
    }
    /* Audio Language */
    if (session->audio_lang) {
	    ccl_dictionary_tput(cws, "al", (void *) session->audio_lang, CCL_DICT_TYPE_STRING);
    }

    /* isLive */
    if (session->is_live >= 0) {
        ccl_dictionary_tput(cws, "lv", session->is_live ? CCL_NUMBER_TO_POINTER(1) : CCL_NUMBER_TO_POINTER(0), CCL_DICT_TYPE_BOOL);
    }

    /* CDNServerIP, a string labeling the CDN Server IP currently in use */
    if (session->monitor->CDNServerIP) {
        ccl_dictionary_tput(cws, "csi", (void *) session->monitor->CDNServerIP, CCL_DICT_TYPE_STRING);
    }

    /* dropped_frame_total, a number totaling the dropped frame count in video session */
    if (session->monitor->dropped_frame_total) {
        ccl_dictionary_tput(cws, "dftot", CCL_NUMBER_TO_POINTER(session->monitor->dropped_frame_total), CCL_DICT_TYPE_NUMBER);
    }

    /* dropped_frame_count, a number of the dropped frame count in video session since last reported */
    if (session->monitor->dropped_frame_count) {
        ccl_dictionary_tput(cws, "dfcnt", CCL_NUMBER_TO_POINTER(session->monitor->dropped_frame_count), CCL_DICT_TYPE_NUMBER);
        session->monitor->dropped_frame_count = 0; //reset for the next HB
    }

    /* dck value extrcted from bid id */
    if(strlen(session->dck_value) > 0) {
        ccl_dictionary_tput(cws, "dck", (void *) session->dck_value, CCL_DICT_TYPE_STRING);
    }

}

static void compose_hbinfos_fields(ccl_dictionary_t *cws, ccl_session_t *session) {
    int queue_size = 0;

    if(NULL == cws || NULL == session) {
        return;
    }

    /** Check if session has HB infos */
    if (session->hbinfos_queue != NULL && ccl_queue_size(session->hbinfos_queue) > 0) {
        /** Get all the elemets from hbinfo queue */
        void **tmp = ccl_queue_get_all(session->hbinfos_queue, &queue_size);
        if(tmp != NULL && queue_size > 0) {
            int i;
            /** Allocate an array for queue size */
            ccl_dictionary_t **hbinfos_array = (ccl_dictionary_t**)gPlatformIf->mem_alloc((size_t)
                                                (queue_size+1) * sizeof(ccl_dictionary_t*));

            /** Copy all the hbinfos and update accordingly */
            for(i = 0; i < queue_size; i++) {
                /** Create a duplicate copy of hbinfo as we might modify it */
                ccl_dictionary_t *hbInfo_copy = ccl_dictionary_duplicate((void*)tmp[i]);

                /** Get the error value from hbinfo */
                char *error = ccl_dictionary_tget(hbInfo_copy, "err");
                /** If error value is pending then set rtt as -1 */
                if(error != NULL && 0 == strcmp(error, BACKEND_RESPONSE_PENDING)) {
                    int tmp_num = -1;
                    ccl_dictionary_tput(hbInfo_copy, "rtt", CCL_NUMBER_TO_POINTER(tmp_num), CCL_DICT_TYPE_NUMBER);
                }
                hbinfos_array[i] = (ccl_dictionary_t*)hbInfo_copy;
            }
            /** Set the entry after hbinfos as 0 */
            hbinfos_array[i] = 0;

            /** Add the hbinfos to cws dictionary */
            ccl_dictionary_tput(cws, "hbinfos", hbinfos_array, CCL_DICT_TYPE_DICTIONARY | CCL_DICT_TYPE_ARRAY);

            /** Free the resources */
            gPlatformIf->mem_free(tmp);
            gPlatformIf->mem_free(hbinfos_array);
        }
    }
}


static char *compose_request(ccl_session_t *session)
{
    ccl_notifier_context_t *monitor;
    int sflag;
    ccl_dictionary_t *cws;
    char *json;

    if (!session) {
        return NULL;
    }

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    /* can be null */
    monitor = session->monitor;

    if (ccl_session_is_global(session)) {
        sflag = CCL_CAPABILITY_GLOBAL;
    } else {
        if (monitor && monitor->is_monitoring) {
            sflag = (CCL_CAPABILITY_VIDEO|CCL_CAPABILITY_QUALITY_METRICS|CCL_CAPABILITY_BITRATE_METRICS);
        } else {
            sflag = CCL_CAPABILITY_VIDEO;
        }
    }

    /* From the CWS 1.7 protocol spec */

    /* Mandatory Fields */
    compose_mandatory_fields(cws, session, sflag);
    /* Optional Fields */
    compose_optional_fields(cws, session, sflag);
    /* Required Fields for Video Sessions */
    compose_video_session_required_fields(cws, session, sflag);
    /* Optional Fields for Video Sessions */
    compose_video_session_optional_fields(cws, session, sflag);
    /* HBInfos fields */
    compose_hbinfos_fields(cws, session);
    json = ccl_dictionary_to_json(cws);
    ccl_dictionary_destroy(cws);
    return json;
}

static int parse_response(const char *response, unsigned int response_length)
{
    const char *buf = response;
    int i;
    void *pval;
    const char *sval, *error = NULL;
    int ival;
    unsigned int sessionId = 0;
    ccl_session_t *session = NULL;
    ccl_dictionary_t *tbl, *cfg;
    int seq_num = 0;

    if (buf == NULL || *buf == 0 || response_length == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "Empty response");
        return -1;
    }

    i = 0;

    /* remove extra spaces and tabs in beginning */
    while (buf[i] == ' ' || buf[i] == '\t') i++;

    /* remove the first double quote */
    if (buf[i] == '"') i++;

    tbl = ccl_dictionary_from_json(&buf[i]);

    if (!tbl) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "Can not parse the response: %s", response);
        return -1;
    }

    /* type */
    sval = (const char *) ccl_dictionary_tget(tbl, "t");
    if (sval != NULL) {
        if (ccl_strcasecmp(sval, "CwsServerResponse") != 0) {
            /* immediately returns */
            ccl_dictionary_destroy(tbl);
            return -1;
        }
        /* CONSOLE_LOG_DEBUG("Response: %s:%s", "t", sval); */
    }

    /* error */
    sval = (const char *) ccl_dictionary_tget(tbl, "err");
    if (sval != NULL) {
        if (ccl_strcasecmp(sval, "ok") != 0) {
            /* error message */
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "Response: err:%s", sval);
            /*
            sval = (const char *) ccl_dictionary_tget(tbl, "pver");
            if (ccl_strcasecmp(gProtocol->version, sval) != 0) {
                // speak a different protocol version
            }
            */
            ccl_dictionary_destroy(tbl);
            return -1;
        }
        /* CONSOLE_LOG_DEBUG("Response: %s:%s", "err", sval); */
        error = sval;
    }

    /* sequence number */
    pval = ccl_dictionary_tget(tbl, "seq");
    if (pval != NULL) {
        seq_num = (int) CCL_POINTER_TO_NUMBER(pval);
    }

#if 0
    /* serverProtocolVersion */
    sval = (const char *) ccl_dictionary_tget(tbl, "pver");
    if (sval != NULL) {
        /* present if if error is not 'ok' */
        /* CONSOLE_LOG_DEBUG("Response: %s:%s", "pver", sval); */
    }
#endif

    /* session_id */
    pval = ccl_dictionary_tget(tbl, "sid");
    if (pval != NULL) {
        sessionId = (unsigned int) CCL_POINTER_TO_NUMBER(pval);
        if (sessionId > 0) {
            session = ccl_session_get(sessionId);
        }
    }

    /* clientId */
    sval = (const char *) ccl_dictionary_tget(tbl, "clid");
    if (sval != NULL && strlen(sval) <= CCL_MAX_CUSTOMER_ID_LENGTH && (strcmp(sval, gClientId) != 0)) {
        //snprintf(gClientId, strlen(sval)+1, "%s", sval);
        memcpy(gClientId, sval, strlen(sval));
        gClientId[strlen(sval)] = 0;
        ccl_save_data();
        if (gClientId[0]) {
            ccl_create_hinted_global_session();
        }
    }

#if 0
    /* serverTimeMS */
    pval = ccl_dictionary_tget(tbl, "svt");
    if (pval != NULL) {
        ival = (int) CCL_POINTER_TO_NUMBER(pval);
    }
#endif

    cfg = (ccl_dictionary_t *)ccl_dictionary_tget(tbl, "cfg");

    if (cfg != NULL) {
        /* sendLogs */
        pval = ccl_dictionary_tget(cfg, "slg");
        if (pval != NULL) {
            ival = (int) CCL_POINTER_TO_NUMBER(pval);
            if (NULL != session && !ccl_session_is_global(session)) {
                session->send_logs = ival ? 1 : 0;
            }
        }

        /* heartbeatIntervalSec */
        pval = ccl_dictionary_tget(cfg, "hbi");
        if (pval != NULL) {
            unsigned int interval;
            ival = (int) CCL_POINTER_TO_NUMBER(pval);
            interval = (unsigned int) ival * 1000;
            ccl_session_change_heartbeat_interval(interval);
        }

        /* Max HBInfos */
        pval = ccl_dictionary_tget(cfg, "maxhbinfos");
        if (pval != NULL) {
            ival = (int) CCL_POINTER_TO_NUMBER(pval);
            if (sessionId > 0) {
                session = ccl_session_get(sessionId);
                if (session) {
                    session->max_hbinfos = ival > 0 ? ival : 0;
                }
            }
        }

        /* gatewayUri */
        sval = (const char *) ccl_dictionary_tget(cfg, "gw");
        if (sval != NULL) {
            unsigned int len = (unsigned int) strlen(sval);
            if (len < CCL_MAX_URL_LENGTH) {
                char *gateway_url = NULL;
                char tmp[CCL_MAX_URL_LENGTH];
                snprintf(tmp, sizeof(tmp), "%s", sval);
                if (tmp[len-1] == '/') {
                  tmp[len-1] = 0;
                }

                /* Support redirection of gateway url for video, ad and normal */
                /* global sessions. Hinted global sessions doesn't support     */
                /* gateway url redirection                                     */
                if (NULL != session && gSettings &&
                    CCL_SESSION_GLOBAL_IPV4 != session->session_type &&
                    CCL_SESSION_GLOBAL_IPV6 != session->session_type) {
                    gateway_url = gSettings->gateway_url;
                }

                if (NULL != gateway_url && strcmp(gateway_url, tmp)) {
                  snprintf(gateway_url, CCL_MAX_URL_LENGTH, "%s", tmp);
                }
            }
        }
    }

    /** Update the hbinfos with heartbeat response */
    if (seq_num >= 0) {
        ccl_session_update_hbinfos_with_response(sessionId, seq_num, error,
                                                (unsigned int)gPlatformIf->epoch_time_ms());
    }

    ccl_dictionary_destroy(tbl);

    return 0;
}

static void compose_event(ccl_dictionary_t *cws, ccl_session_t *session, const char* type)
{
    unsigned int elapsed = 0;
    if(gPlatformIf->epoch_time_ms) {
        elapsed = (unsigned int) (gPlatformIf->epoch_time_ms() - session->starttime);
    }
    ccl_dictionary_tput(cws, "t", (void *) type, CCL_DICT_TYPE_STRING);
    ccl_dictionary_tput(cws, "st", CCL_NUMBER_TO_POINTER(elapsed), CCL_DICT_TYPE_NUMBER);
    ccl_dictionary_tput(cws, "seq", CCL_NUMBER_TO_POINTER(session->event_number++), CCL_DICT_TYPE_NUMBER);

    if (session->monitor != NULL && session->monitor->pif != NULL) {
      int buffer_length = session->monitor->pif->get_buffer_length ? session->monitor->pif->get_buffer_length(session->monitor->data) : -1;
      if (buffer_length >= 0) {
          ccl_dictionary_tput(cws, "bl", CCL_NUMBER_TO_POINTER(buffer_length), CCL_DICT_TYPE_NUMBER);
      }
    }

    /* player head time */
    if (session->monitor != NULL && session->monitor->pif != NULL) {
      int pht = session->monitor->pif->get_playhead_time ? session->monitor->pif->get_playhead_time(session->monitor->data) : -1;
      ccl_dictionary_tput(cws, "pht", CCL_NUMBER_TO_POINTER(pht), CCL_DICT_TYPE_NUMBER);
    }
}

static ccl_dictionary_t *compose_state_change_event(ccl_session_t *session, const char* key, void *newstate, void *oldstate, ccl_dict_type_t type)
{
    ccl_dictionary_t *cws;
    ccl_dictionary_t *oldvalue;
    ccl_dictionary_t *newvalue;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsStateChangeEvent");
    if (oldstate == NULL && (type == CCL_DICT_TYPE_STRING || type == CCL_DICT_TYPE_DICTIONARY || type == CCL_DICT_TYPE_NUMBER)) {
        oldvalue = NULL; /* do not generate the old field */
    } else {
        oldvalue = ccl_dictionary_create();
        if (oldvalue == NULL) {
            ccl_dictionary_destroy(cws);
            return NULL;
        }
        ccl_dictionary_tput(oldvalue, key, oldstate, (int)type);
        ccl_dictionary_tput(cws, "old", oldvalue, CCL_DICT_TYPE_DICTIONARY);
    }

    newvalue = ccl_dictionary_create();
    if (newvalue == NULL) {
        if (oldvalue != NULL) {
            ccl_dictionary_destroy(oldvalue);
        }
        ccl_dictionary_destroy(cws);
        return NULL;
    }
    ccl_dictionary_tput(newvalue, key, newstate, (int)type);
    ccl_dictionary_tput(cws, "new", newvalue, CCL_DICT_TYPE_DICTIONARY);

    return cws;
}

static ccl_dictionary_t *compose_state_change_event_meta_data(ccl_session_t *session,
                                                              ccl_dictionary_t *newData,
                                                              ccl_dictionary_t *oldData)
{
    ccl_dictionary_t *cws = NULL;             //For Prepare JSON of the Event
    ccl_dictionary_t *oldvalue = NULL;        //For Entier OLD Values of the Event
    ccl_dictionary_t *newvalue = NULL;        //For Entier NEW Values of the Event
    ccl_dictionary_t *tempDict = NULL;        //For Temporary.

    const void *tmp = NULL;

    int i = 0;
    int num_list = 0;
    int num_list2 = 0;

    ccl_entry_t **newList = NULL;
    ccl_entry_t **oldList = NULL;

    ccl_entry_t *newListPtr = NULL;
    ccl_entry_t *oldListPtr = NULL;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    oldvalue = ccl_dictionary_create();
    if (oldvalue == NULL) {
        ccl_dictionary_destroy(cws);
        return NULL;
    }

    newvalue = ccl_dictionary_create();
    if (newvalue == NULL) {
        /* oldValue NULL check is done above */
        ccl_dictionary_destroy(oldvalue);
        ccl_dictionary_destroy(cws);
        return NULL;
    }

    newList = ccl_dictionary_entries(newData, &num_list);
    oldList = ccl_dictionary_entries(oldData, &num_list2);

    //Compare the New dictionary list with old dictionary list.

    for (i = 0; i < num_list; i++) {

        //Get Entry
        newListPtr = newList[i];
        oldListPtr = oldList[i];

        if(!strcmp(oldListPtr->key , "lv")) {
            int newIsLive;
            int oldIsLive;

            tmp = ccl_dictionary_get(newData, oldListPtr->key);
            newIsLive =  CCL_POINTER_TO_NUMBER(tmp);

            ccl_dictionary_tput(newvalue,  newListPtr->key,  CCL_NUMBER_TO_POINTER(newIsLive), CCL_DICT_TYPE_BOOL);

            tmp = ccl_dictionary_get(oldData, oldListPtr->key);

            oldIsLive =  CCL_POINTER_TO_NUMBER(tmp);
            if(oldIsLive >= 0) {  //Avoid Unknown state
               ccl_dictionary_tput(oldvalue,  oldListPtr->key,  CCL_NUMBER_TO_POINTER(oldIsLive), CCL_DICT_TYPE_BOOL);
            }

        } else if(!strcmp(oldListPtr->key, "cl") || (!strcmp(oldListPtr->key, "efps")) || (!strcmp(oldListPtr->key, "br")) ||
         (!strcmp(oldListPtr->key, "avgbr")))  {
            int num_value;

            tmp = ccl_dictionary_tget(oldData, oldListPtr->key);

            num_value =  CCL_POINTER_TO_NUMBER(tmp);
            if(num_value > 0) { //Avoid invalid values
                ccl_dictionary_tput(oldvalue, oldListPtr->key,  CCL_NUMBER_TO_POINTER(num_value), CCL_DICT_TYPE_NUMBER);
            }

            tmp = ccl_dictionary_tget(newData, oldListPtr->key);
            num_value =  CCL_POINTER_TO_NUMBER(tmp);

            ccl_dictionary_tput(newvalue, newListPtr->key,  CCL_NUMBER_TO_POINTER(num_value), CCL_DICT_TYPE_NUMBER);
        }

        else if(!strcmp(newListPtr->key, "tags")) {  //Handling Tags.

            //NewTags
            tempDict = (ccl_dictionary_t *)ccl_dictionary_tget(newData, "tags");
            if(ccl_dictionary_size(tempDict) > 0) {
                tempDict =  ccl_dictionary_duplicate(tempDict);
                if(tempDict != NULL){
                    ccl_dictionary_tput(newvalue, "tags", tempDict, CCL_DICT_TYPE_DICTIONARY);
                }
            }

            //OldTags
            tempDict = (ccl_dictionary_t *)ccl_dictionary_tget(oldData, "tags");
            if(ccl_dictionary_size(tempDict) > 0) {
                tempDict = ccl_dictionary_duplicate(tempDict);
                if(tempDict != NULL){
                    ccl_dictionary_tput(oldvalue, "tags", tempDict, CCL_DICT_TYPE_DICTIONARY);
                }
            }
        }
        else { //Only for Strings

            if(!strcmp(oldListPtr->key, "pn") || (!strcmp(oldListPtr->key, "vid"))){
                //Check for Empty and Avoid it.
                void *v = ccl_dictionary_tget(oldData,oldListPtr->key);
                if(strcmp((const char *)v,"")) { //Avoid empty checks.
                   //Valid String
                   ccl_dictionary_tput(oldvalue, oldListPtr->key, oldListPtr->value, CCL_DICT_TYPE_STRING);
                }
                ccl_dictionary_tput(newvalue, oldListPtr->key, newListPtr->value, CCL_DICT_TYPE_STRING);

            }else { //For other Strings, "AssetName, Resolution and URL "
                void *v = ccl_dictionary_tget(oldData,oldListPtr->key);
		            if(strcmp((const char *)v,"")) {  //Avoid Empty checks.
                   ccl_dictionary_tput(oldvalue, oldListPtr->key, oldListPtr->value, CCL_DICT_TYPE_STRING);
                }
                ccl_dictionary_tput(newvalue, newListPtr->key, newListPtr->value, CCL_DICT_TYPE_STRING);
            }
        }
    }
	
    //Add StateChangeEvent When there is valid data to send
    if(ccl_dictionary_size(oldvalue) > 0 || ccl_dictionary_size(newvalue) > 0 ){
        compose_event(cws, session, "CwsStateChangeEvent");
    }

    //Destroy if no valid data to be send
    if(ccl_dictionary_size(newvalue) == 0 && ccl_dictionary_size(oldvalue) == 0) {
        //Destroy
        ccl_dictionary_destroy(cws);
        cws = NULL;
    }

    //Add only valid data value.
    if(ccl_dictionary_size(oldvalue) > 0)  {
        ccl_dictionary_tput(cws, "old", oldvalue, CCL_DICT_TYPE_DICTIONARY);
    }
    else{
        ccl_dictionary_destroy(oldvalue);
    }

    if(ccl_dictionary_size(newvalue) > 0) {
       ccl_dictionary_tput(cws, "new", newvalue, CCL_DICT_TYPE_DICTIONARY);
    }
    else {
        ccl_dictionary_destroy(newvalue);
    }

    //Free entries
    gPlatformIf->mem_free(newList);
    gPlatformIf->mem_free(oldList);

    return cws;
}

static ccl_dictionary_t *compose_playstate_change_event(ccl_session_t *session, ccl_player_state_t new_state, ccl_player_state_t old_state)
{
    return compose_state_change_event(session, "ps", CCL_NUMBER_TO_POINTER(new_state), CCL_NUMBER_TO_POINTER(old_state), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate)
{
    if(-1 == oldbitrate)
        return compose_state_change_event(session, "br", CCL_NUMBER_TO_POINTER(newbitrate), NULL, CCL_DICT_TYPE_NUMBER);
    else
        return compose_state_change_event(session, "br", CCL_NUMBER_TO_POINTER(newbitrate), CCL_NUMBER_TO_POINTER(oldbitrate), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_average_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate)
{
    if(-1 == oldbitrate)
        return compose_state_change_event(session, "avgbr", CCL_NUMBER_TO_POINTER(newbitrate), NULL, CCL_DICT_TYPE_NUMBER);
    else
        return compose_state_change_event(session, "avgbr", CCL_NUMBER_TO_POINTER(newbitrate), CCL_NUMBER_TO_POINTER(oldbitrate), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_efps_change_event(ccl_session_t *session, int newefps, int oldefps)
{
  if(-1 == oldefps)
      return compose_state_change_event(session, "efps", CCL_NUMBER_TO_POINTER(newefps), NULL, CCL_DICT_TYPE_NUMBER);
  else
      return compose_state_change_event(session, "efps", CCL_NUMBER_TO_POINTER(newefps), CCL_NUMBER_TO_POINTER(oldefps), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_pausejoin_change_event(ccl_session_t *session, int newpausejoin, int oldpausejoin)
{
    return compose_state_change_event(session, "pj", CCL_NUMBER_TO_POINTER(newpausejoin), CCL_NUMBER_TO_POINTER(oldpausejoin), CCL_DICT_TYPE_BOOL);
}

static ccl_dictionary_t *compose_resource_change_event(ccl_session_t *session, const char *newresource, const char *oldresource)
{
    return compose_state_change_event(session, "rs", (void *) newresource, (void *) oldresource, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_cdn_name_change_event(ccl_session_t *session, const char *newcdn, const char *oldcdn)
{
    return compose_state_change_event(session, "cdn", (void *) newcdn, (void *) oldcdn, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_CDNServerIP_change_event(ccl_session_t *session, const char *newCDNServerIP, const char *oldCDNServerIP)
{
    return compose_state_change_event(session, "csi", (void *) newCDNServerIP, (void *) oldCDNServerIP, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_asset_name_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    return compose_state_change_event(session, "an", (void *) newname, (void *) oldname, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_viewer_id_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    return compose_state_change_event(session, "vid", (void *) newname, (void *) oldname, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_player_name_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    return compose_state_change_event(session, "pn", (void *) newname, (void *) oldname, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_stream_url_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    return compose_state_change_event(session, "url", (void *) newname, (void *) oldname, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_meta_data_change_event(ccl_session_t * session, ccl_dictionary_t *newData, ccl_dictionary_t *oldData){

     return compose_state_change_event_meta_data(session, newData, oldData);
}

static ccl_dictionary_t *compose_cal_sl_al_change_event(ccl_session_t *session, const char* key, void *newstate, void *oldstate){

     if(!strcmp(oldstate, ""))
     	return compose_state_change_event(session, key,(void *)newstate,NULL,CCL_DICT_TYPE_STRING);
     else
     	return compose_state_change_event(session, key,(void *)newstate,(void *) oldstate,CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_tags_change_event(ccl_session_t *session, ccl_dictionary_t *newtags, ccl_dictionary_t *oldtags)
{
    return compose_state_change_event(session, "tags", newtags, oldtags, CCL_DICT_TYPE_DICTIONARY);
}

static ccl_dictionary_t *compose_video_width_change_event(ccl_session_t *session, int newwidth, int oldwidth)
{
    if(-1 == oldwidth)
        return compose_state_change_event(session, "w", CCL_NUMBER_TO_POINTER(newwidth), NULL, CCL_DICT_TYPE_NUMBER);
    else
        return compose_state_change_event(session, "w", CCL_NUMBER_TO_POINTER(newwidth), CCL_NUMBER_TO_POINTER(oldwidth), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_video_height_change_event(ccl_session_t *session, int newheight, int oldheight)
{
    if(-1 == oldheight)
        return compose_state_change_event(session, "h", CCL_NUMBER_TO_POINTER(newheight), NULL, CCL_DICT_TYPE_NUMBER);
    else
        return compose_state_change_event(session, "h", CCL_NUMBER_TO_POINTER(newheight), CCL_NUMBER_TO_POINTER(oldheight), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_wifi_link_encryption_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    return compose_state_change_event(session, "le", (void *) newname, (void *) oldname, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_wifi_ssid_change_event(ccl_session_t *session, const char *newid, const char *oldid)
{
    return compose_state_change_event(session, "ssid", (void *) newid, (void *) oldid, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_network_connection_type_change_event(ccl_session_t *session, const char *newtype, const char *oldtype)
{
    return compose_state_change_event(session, "ct", (void *) newtype, (void *) oldtype, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_islive_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    return compose_state_change_event(session, "lv", CCL_NUMBER_TO_POINTER(newvalue), CCL_NUMBER_TO_POINTER(oldvalue), CCL_DICT_TYPE_BOOL);
}

static ccl_dictionary_t *compose_content_length_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    if(-1 == oldvalue)
        return compose_state_change_event(session, "cl", CCL_NUMBER_TO_POINTER(newvalue), NULL, CCL_DICT_TYPE_NUMBER);
    else
    return compose_state_change_event(session, "cl", CCL_NUMBER_TO_POINTER(newvalue), CCL_NUMBER_TO_POINTER(oldvalue), CCL_DICT_TYPE_NUMBER);
}

static ccl_dictionary_t *compose_dropped_frame_count_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    if(-1 == oldvalue) {
        return compose_state_change_event(session, "dfcnt", CCL_NUMBER_TO_POINTER(newvalue), NULL, CCL_DICT_TYPE_NUMBER);
    }
    else {
        return compose_state_change_event(session, "dfcnt", CCL_NUMBER_TO_POINTER(newvalue), CCL_NUMBER_TO_POINTER(oldvalue), CCL_DICT_TYPE_NUMBER);
    }
}

static ccl_dictionary_t *compose_dropped_frame_total_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    if(-1 == oldvalue) {
        return compose_state_change_event(session, "dftot", CCL_NUMBER_TO_POINTER(newvalue), NULL, CCL_DICT_TYPE_NUMBER);
    }
    else {
        return compose_state_change_event(session, "dftot", CCL_NUMBER_TO_POINTER(newvalue), CCL_NUMBER_TO_POINTER(oldvalue), CCL_DICT_TYPE_NUMBER);
    }
}
static ccl_dictionary_t *compose_dck_change_event(ccl_session_t *session, const char *newvalue, const char *oldvalue)
{
    return compose_state_change_event(session, "dck", (void *)newvalue, (void *)oldvalue, CCL_DICT_TYPE_STRING);
}

static ccl_dictionary_t *compose_error_event(ccl_session_t *session, const char *error, int is_fatal)
{
    ccl_dictionary_t *cws;

    if (error == NULL) {
        return NULL;
    }

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsErrorEvent");

    if (is_fatal) {
        ccl_dictionary_tput(cws, "ft", CCL_NUMBER_TO_POINTER(1), CCL_DICT_TYPE_BOOL);
    } else {
        ccl_dictionary_tput(cws, "ft", CCL_NUMBER_TO_POINTER(0), CCL_DICT_TYPE_BOOL);
    }

    ccl_dictionary_tput(cws, "err", (void *) error, CCL_DICT_TYPE_STRING);

    return cws;
}

static ccl_dictionary_t *compose_custom_event(ccl_session_t *session, const char *name, ccl_dictionary_t *event)
{
    ccl_dictionary_t *cws;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsCustomEvent");

    ccl_dictionary_tput(cws, "name", (void *) name, CCL_DICT_TYPE_STRING);
    ccl_dictionary_tput(cws, "attr", event, CCL_DICT_TYPE_DICTIONARY);

    return cws;
}

static ccl_dictionary_t *compose_session_end_event(ccl_session_t *session)
{
    ccl_dictionary_t *cws;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsSessionEndEvent");

    return cws;
}

static ccl_dictionary_t *compose_seek_event(ccl_session_t *session, int actiontype, int seektoposition)
{
    ccl_dictionary_t *cws;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsSeekEvent");

    switch (actiontype) {
      case CCL_PLAYER_SEEK_START:
        ccl_dictionary_tput(cws, "act", (void *)"pss", CCL_DICT_TYPE_STRING);
        break;
      case CCL_PLAYER_SEEK_END:
        ccl_dictionary_tput(cws, "act", (void *)"pse", CCL_DICT_TYPE_STRING);
        break;
      case CCL_USER_BUTTON_DOWN:
        ccl_dictionary_tput(cws, "act", (void *)"bd", CCL_DICT_TYPE_STRING);
        break;
      case CCL_USER_BUTTON_UP:
        ccl_dictionary_tput(cws, "act", (void *)"bu", CCL_DICT_TYPE_STRING);
        break;
      default:
        break;
    }

    if (seektoposition >= 0) {
        ccl_dictionary_tput(cws, "skto", CCL_NUMBER_TO_POINTER(seektoposition), CCL_DICT_TYPE_NUMBER);
    }

    return cws;
}

static ccl_dictionary_t *compose_datasamples_event(ccl_session_t *session)
{
    ccl_dictionary_t *cws;

    if ((cws = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    compose_event(cws, session, "CwsDataSamplesEvent");

    return cws;
}

static char *compose_log_message(ccl_session_t *session, const char *flag, const char *message)
{
    char log[CCL_BUFSIZE] = {0};
    uint64_t tmp = 0;
    double ts;

    if (gPlatformIf->epoch_time_ms) {
        tmp = gPlatformIf->epoch_time_ms();
    }
    ts = (double) tmp / (double) 1000;

    /* Timestamp ErrorFlag_opt SessionId_opt Message */

    if(session->session_type == CCL_SESSION_GLOBAL) {
        if (flag == NULL || *flag == 0) {
            snprintf(log, sizeof(log), "[%.3f] %s", ts, message);
        } else {

            snprintf(log, sizeof(log), "[%.3f] %s %s", ts, flag, message);
        }
    } else {
        if (flag == NULL || *flag == 0) {
            snprintf(log, sizeof(log), "[%.3f] sid=%d %s", ts, session->session_id, message);

        } else {
            snprintf(log, sizeof(log), "[%.3f] %s sid=%d %s", ts, flag, session->session_id, message);
        }
    }

    return ccl_strdup(log);
}

static ccl_dictionary_t * compose_platform_metadata(void)
{
    ccl_dictionary_t *dic;
    const char *device_type;

    if ((dic = ccl_dictionary_create()) == NULL) {
        return NULL;
    }

    ccl_dictionary_put(dic, "sch", CCL_PLATFORM_METADATA_SCHEMA);
    if (gProtocol->platform_metadata->device_brand[0]) {
        ccl_dictionary_put(dic, "dvb", gProtocol->platform_metadata->device_brand);
    }
    if (gProtocol->platform_metadata->device_manufacturer[0]) {
        ccl_dictionary_put(dic, "dvma", gProtocol->platform_metadata->device_manufacturer);
    }
    if (gProtocol->platform_metadata->device_model[0]) {
        ccl_dictionary_put(dic, "dvm", gProtocol->platform_metadata->device_model);
    }
    device_type = device_type_to_string(gProtocol->platform_metadata->device_type);
    if (device_type != NULL) {
        ccl_dictionary_put(dic, "dvt", device_type);
    }
    if (gProtocol->platform_metadata->device_version[0]) {
        ccl_dictionary_put(dic, "dvv", gProtocol->platform_metadata->device_version);
    }
    if (gProtocol->platform_metadata->framework_name[0]) {
        ccl_dictionary_put(dic, "fw", gProtocol->platform_metadata->framework_name);
    }
    if (gProtocol->platform_metadata->framework_version[0]) {
        ccl_dictionary_put(dic, "fwv", gProtocol->platform_metadata->framework_version);
    }
    if (gProtocol->platform_metadata->operating_system_name[0]) {
        ccl_dictionary_put(dic, "os", gProtocol->platform_metadata->operating_system_name);
    }
    if (gProtocol->platform_metadata->operating_system_version[0]) {
        ccl_dictionary_put(dic, "osv", gProtocol->platform_metadata->operating_system_version);
    }
    if (gProtocol->platform_metadata->screen_height > 0 && gProtocol->platform_metadata->screen_width > 0 &&
        gProtocol->platform_metadata->screen_scale_factor > 0) {
        ccl_dictionary_tput(dic, "sh", CCL_NUMBER_TO_POINTER(gProtocol->platform_metadata->screen_height), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(dic, "sw", CCL_NUMBER_TO_POINTER(gProtocol->platform_metadata->screen_width), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(dic, "scf", &gProtocol->platform_metadata->screen_scale_factor, CCL_DICT_TYPE_REAL);
    }

    return dic;
}

const char * device_type_to_string(ccl_device_type_t device_type)
{
    const char * device_type_string = NULL;
    switch (device_type) {
        case CCL_DEVICE_TYPE_DESKTOP:
            device_type_string = "DESKTOP";
            break;
        case CCL_DEVICE_TYPE_CONSOLE:
            device_type_string = "Console";
            break;
        case CCL_DEVICE_TYPE_SETTOP:
            device_type_string = "Settop";
            break;
        case CCL_DEVICE_TYPE_MOBILE:
            device_type_string = "Mobile";
            break;
        case CCL_DEVICE_TYPE_TABLET:
            device_type_string = "Tablet";
            break;
        case CCL_DEVICE_TYPE_SMARTTV:
            device_type_string = "SmartTV";
            break;
        case CCL_DEVICE_TYPE_VEHICLE:
            device_type_string = "Vehicle";
            break;
        case CCL_DEVICE_TYPE_OTHER:
            device_type_string = "Other";
            break;
        case CCL_DEVICE_TYPE_UNKNOWN:
            break;
    }
    return device_type_string;
}

const char * device_category_to_string(ccl_device_category_t device_category)
{
    const char * device_category_string = NULL;
    switch (device_category) {
        case CCL_DEVICE_CATEGORY_INVALID:
            device_category_string = "INVALID";
            break;
        case CCL_DEVICE_CATEGORY_AND:
            device_category_string = "AND";
            break;
        case CCL_DEVICE_CATEGORY_APL:
            device_category_string = "APL";
            break;
        case CCL_DEVICE_CATEGORY_CHR:
            device_category_string = "CHR";
            break;
        case CCL_DEVICE_CATEGORY_DSKAPP:
            device_category_string = "DSKAPP";
            break;
        case CCL_DEVICE_CATEGORY_SIMULATOR:
            device_category_string = "SIMULATOR";
            break;
        case CCL_DEVICE_CATEGORY_KAIOS:
            device_category_string = "KAIOS";
            break;
        case CCL_DEVICE_CATEGORY_LGTV:
            device_category_string = "LGTV";
            break;
        case CCL_DEVICE_CATEGORY_LNX:
            device_category_string = "LNX";
            break;
        case CCL_DEVICE_CATEGORY_NINTENDO:
            device_category_string = "NINTENDO";
            break;
        case CCL_DEVICE_CATEGORY_PS:
            device_category_string = "PS";
            break;
        case CCL_DEVICE_CATEGORY_RK:
            device_category_string = "RK";
            break;
        case CCL_DEVICE_CATEGORY_SAMSUNGTV:
            device_category_string = "SAMSUNGTV";
            break;
        case CCL_DEVICE_CATEGORY_VIDAA:
            device_category_string = "VIDAA";
            break;
        case CCL_DEVICE_CATEGORY_VIZIOTV:
            device_category_string = "VIZIOTV";
            break;
        case CCL_DEVICE_CATEGORY_WEB:
            device_category_string = "WEB";
            break;
        case CCL_DEVICE_CATEGORY_WIN:
            device_category_string = "WIN";
            break;
        case CCL_DEVICE_CATEGORY_XB:
            device_category_string = "XB";
            break;
        default:
            device_category_string = NULL;
            break;
    }
    return device_category_string;
}
#endif /*BUILD_APP_ONLY*/



static ccl_platform_metadata_t mPlatformMetadata;

static ccl_protocol_t mProtocolInterface24 = {
    "2.6",
    &mPlatformMetadata,
#ifndef BUILD_APP_ONLY
    compose_request,
    parse_response,
    compose_playstate_change_event,
    compose_bitrate_change_event,
    compose_pausejoin_change_event,
    compose_resource_change_event,
    compose_cdn_name_change_event,
    compose_asset_name_change_event,
    compose_tags_change_event,
    compose_error_event,
    compose_custom_event,
    compose_session_end_event,
    compose_log_message,
    compose_platform_metadata,

    // 2.2 addition
    compose_seek_event,
    compose_datasamples_event,

    // 2.4 addition
    compose_viewer_id_change_event,
    compose_player_name_change_event,
    compose_stream_url_change_event,
    compose_video_width_change_event,
    compose_video_height_change_event,
    compose_network_connection_type_change_event,
    compose_wifi_link_encryption_change_event,
    compose_wifi_ssid_change_event,
    compose_islive_change_event,
    compose_content_length_change_event,
    compose_average_bitrate_change_event,
    compose_meta_data_change_event,
    compose_CDNServerIP_change_event,
    compose_efps_change_event,
    compose_dropped_frame_total_change_event,
    compose_dropped_frame_count_change_event,

    // 2.6 Addition
    compose_cal_sl_al_change_event,
	compose_dck_change_event,
#endif /*!BUILD_APP_ONLY*/
};
ccl_protocol_t *gProtocol = &mProtocolInterface24;
