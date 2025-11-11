#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "monitor.h"
#include "protocol.h"
#include "dictionary.h"
#include "ccl_bidid.h"
#include "list.h"
#include "cJSON.h"


#define AD_SESSION_ID_KEY    "c3.csid"
#define MAX_EVENT_QUEUE_SIZE 128
#define MAX_LOG_QUEUE_SIZE   32


#define SESSION_TIMER_WAITING_TIME (10 * 1000)

#define IS_EMPTY(s) ((s) == NULL || s[0] == '\0')

extern ccl_platform_t *gPlatformIf;

static ccl_dictionary_t *mSessionTable  = NULL;
static void *mSessionLock = NULL;
static void *mResponseLock = NULL;

static ccl_global_metadata_t mGlobalMetadata;
ccl_global_metadata_t *pGlobalMetadata = &mGlobalMetadata;

/** Global Heartbeat's timer */
static void *mGlobalTimer = NULL;


#ifndef BUILD_APP_ONLY
extern ccl_session_t *mGlobalSession;
extern ccl_session_t *mGlobalSessionIPv4;
extern ccl_session_t *mGlobalSessionIPv6;

static void heartbeat_check(void *arg);

static void set_content_info(ccl_session_t *session, ccl_content_info_t *info);
void ccl_session_app_backgrounded(void);
void ccl_session_app_foregrounded(void);
void send_video_events_to_eco(ccl_video_to_app_events_t *event_info, ccl_session_t *session);
void send_ad_events_to_eco(int flag, ad_pod_info_t *pod_info, ad_type_t ad_type, ccl_session_t *session);
void send_content_info_events_to_eco(ccl_session_t *session, ccl_dictionary_t *newData, ccl_dictionary_t *oldData);

extern void notifier_set_video_size(ccl_notifier_context_t *ctx, int width, int height);
extern void notifier_set_player_state(ccl_notifier_context_t *ctx, ccl_player_state_t new_state);
extern void cat_report_video_events(cJSON* arg);
cJSON* cat_util_dictionary_to_json(ccl_dictionary_t* dict);

/* exposed for the unit testing */
extern void heartbeat_send(ccl_session_t *session);

static char * aPodPosition [] = {
 "Bumper",
 "Pre-roll",
 "Mid-roll",
 "Post-roll",
 "Unknown"
};

int ccl_session_init(void)
{
    if (gPlatformIf->mutex_init != NULL) {
        mResponseLock = gPlatformIf->mutex_init();
    } else {
        mResponseLock = NULL;
    }
    return mResponseLock ? 0 : -1;
}

void ccl_session_done(void)
{
    if (NULL != mGlobalTimer) {
        if (gPlatformIf->destroy_timer) {
            gPlatformIf->destroy_timer(mGlobalTimer);
            mGlobalTimer = NULL;
        }
    }

    if (mResponseLock != NULL && gPlatformIf->mutex_destroy != NULL) {
        gPlatformIf->mutex_destroy(mResponseLock);
    }
    mResponseLock = NULL;
}

void ccl_session_update_content_info(ccl_session_t *session, const ccl_content_info_t *info)
{
    const char* valueString = NULL;
    int updated = 0;

    if (!session || !info) return;

    ccl_dictionary_t *oldMetaData = ccl_dictionary_create();
    if(oldMetaData == NULL ) return;
    ccl_dictionary_t *newMetaData = ccl_dictionary_create();
    if(newMetaData == NULL ) {
       ccl_dictionary_destroy(oldMetaData);
       return;
    }

	if (!IS_EMPTY(info->asset_name)) {
		if(!IS_EMPTY(session->asset_name)) {
			valueString = session->asset_name;
		}
		else{
			valueString = "";
		}

		if (strcmp(info->asset_name, valueString)) {
			ccl_dictionary_put(oldMetaData, "an", valueString);
			ccl_dictionary_put(newMetaData, "an", info->asset_name);
			gPlatformIf->mem_free(session->asset_name);
			session->asset_name = ccl_strdup(info->asset_name);
			updated = 1;
		}
	}

    if (!IS_EMPTY(info->viewer_id)) {

        if(!IS_EMPTY(session->viewer_id)) {
            valueString = session->viewer_id;
        }
        else{
            valueString = "";
        }

        if(strcmp(info->viewer_id, valueString)) {
            ccl_dictionary_put(oldMetaData, "vid", valueString);
            ccl_dictionary_put(newMetaData, "vid", info->viewer_id);

            gPlatformIf->mem_free(session->viewer_id);
            session->viewer_id = ccl_strdup(info->viewer_id);
            updated = 1;//
        }
    }
    if (!IS_EMPTY(info->player_name)) {

        if(!IS_EMPTY(session->player_name)) {
            valueString = session->player_name;
        }
        else{
            valueString = "";
        }

        if(strcmp(info->player_name, valueString)) {
            ccl_dictionary_put(oldMetaData, "pn", valueString);
            ccl_dictionary_put(newMetaData, "pn", info->player_name);

            gPlatformIf->mem_free(session->player_name);
            session->player_name = ccl_strdup(info->player_name);

            updated = 1; //
        }
    }
    if (!IS_EMPTY(info->stream_url)) {
        if(!IS_EMPTY(session->stream_url)) {
            valueString = session->stream_url;
        }
        else{
            valueString = "";
        }

        if(strcmp(info->stream_url, valueString)) {
            ccl_dictionary_put(oldMetaData, "url", valueString);
            ccl_dictionary_put(newMetaData, "url", info->stream_url);

            gPlatformIf->mem_free(session->stream_url);
            session->stream_url = ccl_strdup(info->stream_url);

            updated = 1;//
        }
    }

    if (!IS_EMPTY(info->default_cdn)) {

        if(!IS_EMPTY(session->monitor->cdn)) {
            valueString = session->monitor->cdn;
        }
        else{
            valueString = "";
        }

        if(strcmp(info->default_cdn, valueString)) {

            ccl_dictionary_put(oldMetaData, "cdn", valueString);
            ccl_dictionary_put(newMetaData, "cdn", info->default_cdn);

            gPlatformIf->mem_free(session->monitor->cdn);
            session->monitor->cdn = ccl_strdup(info->default_cdn);

            updated = 1; //
        }
    }

    if (!IS_EMPTY(info->default_resource)) {

        if(!IS_EMPTY(session->monitor->resource)) {
            valueString = session->monitor->resource;
        }
        else{
            valueString = "";
        }

        if(strcmp(info->default_resource, valueString)) {

            ccl_dictionary_put(oldMetaData, "rs", valueString);
            ccl_dictionary_put(newMetaData, "rs", info->default_resource);

            gPlatformIf->mem_free(session->monitor->resource);
            session->monitor->resource = ccl_strdup(info->default_resource);
            updated = 1; //
        }
    }

    /* Encoded FrameRate
    if (info->encoded_fps >= 0 && info->encoded_fps != session->encoded_fps) {

        ccl_dictionary_tput(oldMetaData, "efps", CCL_NUMBER_TO_POINTER(session->encoded_fps), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "efps", CCL_NUMBER_TO_POINTER(info->encoded_fps), CCL_DICT_TYPE_NUMBER);

        session->encoded_fps = info->encoded_fps;
        updated = 1;//
    }
    */

    if (info->is_live >= 0 && info->is_live != session->is_live) {

        ccl_dictionary_tput(oldMetaData, "lv", CCL_NUMBER_TO_POINTER(session->is_live), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "lv", CCL_NUMBER_TO_POINTER(info->is_live), CCL_DICT_TYPE_NUMBER);

        session->is_live = info->is_live;
        updated = 1;//
    }

    if (info->duration >= 0 && info->duration != session->content_length) {

        ccl_dictionary_tput(oldMetaData, "cl",  CCL_NUMBER_TO_POINTER(session->content_length),CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "cl",  CCL_NUMBER_TO_POINTER(info->duration),CCL_DICT_TYPE_NUMBER);

        session->content_length = info->duration;
        updated = 1;//
    }

    int merged = 0;
    if(session->tags && info->tags) {

        ccl_dictionary_t *oldDelta = ccl_dictionary_create();
        if(oldDelta == NULL ) return;

        ccl_dictionary_t *newDelta = ccl_dictionary_create();
        if(newDelta == NULL ) {
            ccl_dictionary_destroy(oldDelta);
            return;
        }

        ccl_dictionary_t *newtags = ccl_dictionary_merge_ext(session->tags, info->tags,
                                                             oldDelta, newDelta, &merged);
        if(merged) {
            //Dictionary instance will be consumed by "ccl_session_tags_change_event" so pass copy
            ccl_dictionary_tput(oldMetaData, "tags",  oldDelta, CCL_DICT_TYPE_DICTIONARY);
            ccl_dictionary_tput(newMetaData, "tags",  newDelta, CCL_DICT_TYPE_DICTIONARY);

            updated = 1;//
        }
        if(newtags) {
            ccl_dictionary_destroy(session->tags);
            //It is already duplicated dictionary.
            session->tags = newtags;
        }

        if (!merged) {
            /*oldDelta & newDelta are already NULL checked */
            ccl_dictionary_destroy(oldDelta);
            ccl_dictionary_destroy(newDelta);
        }
    }
    else if(info->tags) {
        ccl_dictionary_t *newtags = ccl_dictionary_duplicate(info->tags);
        //Dictionary instance will be consumed by "ccl_session_tags_change_event" so pass copy
        ccl_dictionary_tput(newMetaData, "tags",  newtags, CCL_DICT_TYPE_DICTIONARY);

        //Empty if there is no old tag.
        ccl_dictionary_t *emptytag = ccl_dictionary_create();
        ccl_dictionary_tput(oldMetaData, "tags", emptytag, CCL_DICT_TYPE_DICTIONARY);

        ccl_dictionary_destroy(session->tags);
        session->tags = ccl_dictionary_duplicate(info->tags);

        updated = 1;//
    }
    //No new data, ignore sending event.
    if(!updated) {

        //Destroy Allocated dictionary
        ccl_dictionary_destroy(oldMetaData);
        ccl_dictionary_destroy(newMetaData);

    	char buf[CCL_BUFSIZE] = {0};
        snprintf(buf, sizeof(buf), "No Metadata change ");
        ccl_session_log(session, "INFO:", buf);
        return;
    }

    //MetaData Change Event
    ccl_session_meta_data_change_event(session, newMetaData, oldMetaData);

    //Destroy Allocated dictionary
    ccl_dictionary_destroy(oldMetaData);
    ccl_dictionary_destroy(newMetaData);

    return;
}


// initial setting of content info to the session
void set_content_info(ccl_session_t *session, ccl_content_info_t *info)
{
    char buf[CCL_BUFSIZE] = {0};
    const char* valueString = NULL;
    int updated = 0;


    if (!session || !info) return;

    ccl_dictionary_t *oldMetaData = ccl_dictionary_create();
    ccl_dictionary_t *newMetaData = ccl_dictionary_create();


    if(oldMetaData == NULL || newMetaData == NULL) return;

    if (!IS_EMPTY(info->asset_name)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "an", valueString);
        ccl_dictionary_put(newMetaData, "an", info->asset_name);
        session->asset_name = ccl_strdup(info->asset_name);
        updated = 1;
    } else {
	    session->asset_name = ccl_strdup("");
        snprintf(buf, sizeof(buf), "Missing asset name during session creation");
        ccl_session_log(session, "INFO:",  buf);
    }

    if (!IS_EMPTY(info->viewer_id)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "vid", valueString);
        ccl_dictionary_put(newMetaData, "vid", info->viewer_id);
        session->viewer_id = ccl_strdup(info->viewer_id);
        updated = 1;
    } else {
      snprintf(buf, sizeof(buf), "Missing viewerId during session creation");
      ccl_session_log(session, "INFO:",  buf);
    }

    if (!IS_EMPTY(info->player_name)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "pn", valueString);
        ccl_dictionary_put(newMetaData, "pn", info->player_name);
        session->player_name = ccl_strdup(info->player_name);
        updated = 1;
    } else {
      snprintf(buf, sizeof(buf), "Missing player name during session creation");
      ccl_session_log(session, "INFO:",  buf);
    }
    if (!IS_EMPTY(info->stream_url)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "url", valueString);
        ccl_dictionary_put(newMetaData, "url", info->stream_url);
        session->stream_url = ccl_strdup(info->stream_url);
        updated = 1;
    }

    if (info->is_live >= 0) {
        int tmp = -1;
        ccl_dictionary_tput(oldMetaData, "lv", CCL_NUMBER_TO_POINTER(tmp), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "lv", CCL_NUMBER_TO_POINTER(info->is_live), CCL_DICT_TYPE_NUMBER);
        session->is_live = info->is_live;
        updated = 1;
    } else {
      snprintf(buf, sizeof(buf), "Missing stream type during session creation");
      ccl_session_log(session, "INFO:",  buf);
    }
    if (info->duration > 0) {
        int tmp = -1;
        ccl_dictionary_tput(oldMetaData, "cl",  CCL_NUMBER_TO_POINTER(tmp), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "cl",  CCL_NUMBER_TO_POINTER(info->duration), CCL_DICT_TYPE_NUMBER);
        session->content_length = info->duration;
        updated = 1;
    }
    if (!IS_EMPTY(info->default_cdn)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "cdn", valueString);
        ccl_dictionary_put(newMetaData, "cdn", info->default_cdn);
        session->monitor->cdn = ccl_strdup(info->default_cdn);
        updated = 1;
        //ccl_session_cdnname_change_event(session, session->monitor->cdn, NULL);
    }
    if (!IS_EMPTY(info->default_resource)) {
        valueString = "";
        ccl_dictionary_put(oldMetaData, "rs", valueString);
        ccl_dictionary_put(newMetaData, "rs", info->default_resource);
        session->monitor->resource = ccl_strdup(info->default_resource);
        updated = 1;
        //ccl_session_resource_change_event(session, session->monitor->resource, NULL);
    } else {
      snprintf(buf, sizeof(buf), "Missing resources during session creation");
      ccl_session_log(session, "INFO:",  buf);
    }

    if (info->default_bitrate > 0) {
        int tmp = -1;
        ccl_dictionary_tput(oldMetaData, "br",  CCL_NUMBER_TO_POINTER(tmp), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "br",  CCL_NUMBER_TO_POINTER(info->default_bitrate), CCL_DICT_TYPE_NUMBER);
        //ccl_session_bitrate_change_event(session, info->default_bitrate, -1);
        session->monitor->bitrate = info->default_bitrate;
        updated = 1;
    }

    if (info->default_average_bitrate > 0) {
        int tmp = -1;
        ccl_dictionary_tput(oldMetaData, "avgbr",  CCL_NUMBER_TO_POINTER(tmp), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(newMetaData, "avgbr",  CCL_NUMBER_TO_POINTER(info->default_average_bitrate), CCL_DICT_TYPE_NUMBER);
        session->monitor->average_bitrate = info->default_average_bitrate;
        updated = 1;
    }
    //To Ad associate id.
    if(session->session_type == CCL_SESSION_AD) {
        ccl_session_t *content_session;
        char associate_id[64] = {0};

        if(!info->tags){
            info->tags = ccl_dictionary_create();
        }

        sprintf(associate_id, "%d", session->associate_sid);
        ccl_dictionary_put(info->tags, AD_SESSION_ID_KEY, associate_id);

        //Get associate content session
        content_session = ccl_session_get(session->associate_sid);
        if(content_session) {
           //ViewerID
           if(IS_EMPTY(session->viewer_id)){
               valueString = "";
               ccl_dictionary_put(oldMetaData, "vid", valueString);
               ccl_dictionary_put(newMetaData, "vid", content_session->viewer_id);
               session->viewer_id = strdup(content_session->viewer_id);
               updated = 1;
           }
           //PlayerName/AppName
           if(IS_EMPTY(session->player_name)){
               valueString = "";
               ccl_dictionary_put(oldMetaData, "pn", valueString);
               ccl_dictionary_put(newMetaData, "pn", content_session->player_name);
               session->player_name = strdup(content_session->player_name);
               updated = 1;
           }
        }
    }

    if (info->tags) {
        ccl_dictionary_t *newtags = ccl_dictionary_duplicate(info->tags);
        //Dictionary instance will be consumed by "ccl_session_tags_change_event" so pass copy
        ccl_dictionary_tput(newMetaData, "tags",  newtags, CCL_DICT_TYPE_DICTIONARY);

        //Empty if there is no old tag.
        ccl_dictionary_t *emptytag = ccl_dictionary_create();
        ccl_dictionary_tput(oldMetaData, "tags", emptytag, CCL_DICT_TYPE_DICTIONARY);

        session->tags = ccl_dictionary_duplicate(info->tags);
        updated = 1;
        //ccl_dictionary_t *newtags = ccl_dictionary_duplicate(session->tags);
        /* newtags are consumed by ccl_session_tags_change_event() */
        //ccl_session_tags_change_event(session, newtags, NULL);
    }

    
    //No new data, ignore sending event.
    if(!updated) {
        //Destroy Allocated dictionary
        ccl_dictionary_destroy(oldMetaData);
        ccl_dictionary_destroy(newMetaData);
        snprintf(buf, sizeof(buf), "No Metadata change");
        ccl_session_log(session, "INFO:", buf);
        return;
    }
    else {
        //MetaData Change Event
        ccl_session_meta_data_change_event(session, newMetaData, oldMetaData);
    }

    //Destroy Allocated dictionary
    ccl_dictionary_destroy(oldMetaData);
    ccl_dictionary_destroy(newMetaData);
    return;
}

ccl_session_t **ccl_session_get_sessions(int *length)
{
    ccl_session_t **s;
    ccl_entry_t **p;
    int i;
    if (mSessionTable == NULL) {
        *length = 0;
        return 0;
    }
    if (mSessionLock == NULL && gPlatformIf->rwlock_init != NULL) {
        mSessionLock = gPlatformIf->rwlock_init();
    }

    if (mSessionLock != NULL && gPlatformIf->rwlock_rdlock != NULL) {
        gPlatformIf->rwlock_rdlock(mSessionLock);
    }

    p = ccl_dictionary_entries(mSessionTable, length);
    if (mSessionLock != NULL && gPlatformIf->rwlock_unlock != NULL) {
        gPlatformIf->rwlock_unlock(mSessionLock);
    }

    if (p == NULL || *length == 0) {
        return 0;
    }
    s = (ccl_session_t **) gPlatformIf->mem_alloc(
	sizeof(ccl_session_t *) * (unsigned long) (*length));
    if (s == NULL) {
        *length = 0;
        return NULL;
    }
    for (i = 0; i < *length; i++) {
        s[i] = (ccl_session_t *) p[i]->value;
    }
    gPlatformIf->mem_free(p);
    return s;
}

static void ccl_session_put(ccl_session_t *session)
{
    char buf[CCL_BUFSIZE] = {0};
    if (mSessionLock == NULL && gPlatformIf->rwlock_init != NULL) {
        mSessionLock = gPlatformIf->rwlock_init();
    }
    if (mSessionLock != NULL && gPlatformIf->rwlock_wrlock != NULL) {
        gPlatformIf->rwlock_wrlock(mSessionLock);
    }
    if (mSessionTable == NULL) {
        if ((mSessionTable = ccl_dictionary_create()) == NULL) {
            if (mSessionLock != NULL && gPlatformIf->rwlock_unlock != NULL) {
                gPlatformIf->rwlock_unlock(mSessionLock);
            }
            return;
        }
    }

    snprintf(buf, sizeof(buf), "%u", session->session_id);
    ccl_dictionary_tput(mSessionTable, buf, session, CCL_DICT_TYPE_OBJECT);
    if (mSessionLock != NULL && gPlatformIf->rwlock_unlock != NULL) {
        gPlatformIf->rwlock_unlock(mSessionLock);
    }
}

ccl_session_t *ccl_session_get(unsigned int session_id)
{
    ccl_session_t *session = NULL;
    char buf[CCL_BUFSIZE] = {0};

    if (mSessionTable == NULL) {
        return NULL;
    }
    if (mSessionLock == NULL && gPlatformIf->rwlock_init != NULL) {
        mSessionLock = gPlatformIf->rwlock_init();
    }
    if (mSessionLock != NULL && gPlatformIf->rwlock_wrlock != NULL) {
        gPlatformIf->rwlock_wrlock(mSessionLock);
    }
    snprintf(buf, sizeof(buf), "%u", session_id);
    session = (ccl_session_t *) ccl_dictionary_tget(mSessionTable, buf);
    if (mSessionLock != NULL && gPlatformIf->rwlock_unlock != NULL) {
        gPlatformIf->rwlock_unlock(mSessionLock);
    }
    return session;
}

static void ccl_session_remove(ccl_session_t *session)
{
    int size = 0;
    char buf[CCL_BUFSIZE] = {0};

    if (mSessionTable == NULL) {
        return;
    }

    if (session == NULL) {
        return;
    }

    if (mSessionLock == NULL && gPlatformIf->rwlock_init != NULL) {
        mSessionLock = gPlatformIf->rwlock_init();
    }

    if (mSessionLock != NULL && gPlatformIf->rwlock_wrlock != NULL) {
        gPlatformIf->rwlock_wrlock(mSessionLock);
    }

    snprintf(buf, sizeof(buf), "%u", session->session_id);
    ccl_dictionary_remove(mSessionTable, buf);

    ccl_entry_t **entries = ccl_dictionary_entries(mSessionTable, &size);
    if(entries) {
        gPlatformIf->mem_free(entries);
    }

    if (size == 0) {
        ccl_dictionary_destroy(mSessionTable);
        mSessionTable = NULL;
    }

    if (mSessionLock != NULL && gPlatformIf->rwlock_unlock != NULL) {
        gPlatformIf->rwlock_unlock(mSessionLock);
    }

    if (size == 0) {
        if (mSessionLock != NULL && gPlatformIf->rwlock_destroy != NULL) {
            gPlatformIf->rwlock_destroy(mSessionLock);
        }
        mSessionLock = NULL;
    }
}

ccl_session_t *ccl_session_allocate(ccl_session_info_t *session_info, ccl_content_info_t *info)
{
    ccl_session_t *session = NULL;
    char buf[CCL_BUFSIZE] = { 0 };

    if(!session_info) {
        return NULL;
    }

    if ((session = (ccl_session_t *) gPlatformIf->mem_alloc(
			sizeof(ccl_session_t))) == NULL) {
        return NULL;
    }

    memset(session, 0, sizeof(ccl_session_t));

    /* used a global counter, can a random number used if required */
    if (gPlatformIf->rand) {
        session->session_id = (unsigned int) gPlatformIf->rand();
    }

    session->session_type = session_info->session_type;
    session->associate_sid = session_info->associate_session_id;
    session->event_number = 0;
    session->heartbeat_number = 0;
    session->send_logs = 0;
    session->is_live = -1;
    session->content_length = -1;
    session->event_queue = ccl_queue_create_size(MAX_EVENT_QUEUE_SIZE);
    session->video_width = -1;
    session->video_height = -1;
    session->encoded_fps  = -1;
    session->hbinfos_queue = ccl_queue_create();
    session->max_hbinfos = DEFAULT_MAX_HEARTBEAT_INFOS;
	memset(session->dck_value, 0x00, sizeof(char) * CCL_BIDID_MAX_SIZE);
	
    if (session->monitor == NULL && !ccl_session_is_global(session)) {
        if ((session->monitor = ccl_monitor_create(session)) == NULL) {
            gPlatformIf->mem_free(session);
            return NULL;
        }
    }

    if (gPlatformIf->epoch_time_ms) {
        session->starttime = gPlatformIf->epoch_time_ms();
    }

    if (info) {
        set_content_info(session, info);
    }

    switch(session->session_type) {
        case CCL_SESSION_GLOBAL:
            snprintf(buf, sizeof(buf), "sid=%d Global session started", session->session_id);
            break;
        case CCL_SESSION_GLOBAL_IPV4:
            snprintf(buf, sizeof(buf), "sid=%d Global IPv4 session started", session->session_id);
            break;
        case CCL_SESSION_GLOBAL_IPV6:
            snprintf(buf, sizeof(buf), "sid=%d Global IPv6 session started", session->session_id);
            break;
        case CCL_SESSION_AD:
            snprintf(buf, sizeof(buf), "sid=%d Ad session started", session->session_id);
            break;
        case CCL_SESSION_VIDEO:
            snprintf(buf, sizeof(buf), "sid=%d Video session started", session->session_id);
            break;
        default:
            // Invalid Session Type.
            snprintf(buf,sizeof(buf), "Invalid Session Type");
            break;
    }

    if(pGlobalMetadata->network_connection_type && session->session_type != CCL_SESSION_GLOBAL) {
        ccl_session_network_connection_type_change_event(session, pGlobalMetadata->network_connection_type, NULL);
    }

    if(pGlobalMetadata->wifi_link_encryption && !ccl_session_is_global(session)) {
        ccl_session_wifi_link_encryption_change_event(session, pGlobalMetadata->wifi_link_encryption, NULL);
    }

    //Log
    ccl_session_log(session, "INFO:", buf);

    ccl_session_put(session);

    return session;
}

void ccl_session_free(ccl_session_t *session)
{
    int i, size = 0;
    if (session == NULL) {
        return;
    }


    ccl_session_end_event(session);

    ccl_session_send_heartbeat(session);

    if (mResponseLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(mResponseLock);
    }

    if (session->monitor != NULL) {
        ccl_monitor_destroy(session->monitor);
	session->monitor = NULL;
    }

    if (session->timer != NULL && !ccl_session_is_global(session)) {
        if (gPlatformIf->destroy_timer) {
            gPlatformIf->destroy_timer(session->timer);
	        session->timer = NULL;
        }
    }

    if (session->event_queue != NULL) {
        if (ccl_queue_size(session->event_queue) > 0) {
            void **equeue = ccl_queue_flush(session->event_queue, &size);
            if (equeue) {
                for (i = 0; i < size; i++) {
                    ccl_dictionary_destroy((ccl_dictionary_t *) equeue[i]);
		            equeue[i] = NULL;
                }
                gPlatformIf->mem_free(equeue);
		equeue = NULL;
            }
        }
        ccl_queue_destroy(session->event_queue);
        session->event_queue = NULL;
    }

    if (session->log_queue != NULL) {
        if (ccl_queue_size(session->log_queue) > 0) {
            void **logs = ccl_queue_flush(session->log_queue, &size);
            if (logs) {
                for (i = 0; i < size; i++) {
                    gPlatformIf->mem_free(logs[i]);
                }
                gPlatformIf->mem_free(logs);
            }
        }
        ccl_queue_destroy(session->log_queue);
        session->log_queue = NULL;
    }

    if (session->hbinfos_queue != NULL) {
        if (ccl_queue_size(session->hbinfos_queue) > 0) {
            void **equeue = ccl_queue_flush(session->hbinfos_queue, &size);
            if (equeue) {
                for (i = 0; i < size; i++) {
                    ccl_dictionary_destroy((ccl_dictionary_t *) equeue[i]);
                    equeue[i] = NULL;
                }
                gPlatformIf->mem_free(equeue);
                equeue = NULL;
            }
        }
        ccl_queue_destroy(session->hbinfos_queue);
        session->hbinfos_queue = NULL;
    }

    if (session->asset_name) {
        gPlatformIf->mem_free(session->asset_name);
        session->asset_name = NULL;
    }
    if (session->viewer_id) {
        gPlatformIf->mem_free(session->viewer_id);
        session->viewer_id = NULL;
    }
    if (session->player_name) {
        gPlatformIf->mem_free(session->player_name);
        session->player_name = NULL;
    }
    if (session->stream_url) {
        gPlatformIf->mem_free(session->stream_url);
        session->stream_url = NULL;
    }
    if (session->tags) {
        ccl_dictionary_destroy(session->tags);
        session->tags = NULL;
    }

    ccl_session_remove(session);

    if(session) gPlatformIf->mem_free(session);

    if (mResponseLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(mResponseLock);
    }
}

int ccl_session_start(ccl_session_t *session)
{
    void **timer = NULL;
    void *timer_param = NULL;
    if (session == NULL) {
        return -1;
    }

    if (ccl_session_is_global(session)) {
        timer = &mGlobalTimer;
        timer_param = NULL;
    } else if (session->timer == NULL) {
        timer = &session->timer;
        timer_param = session;
    }

    if (NULL != timer && NULL == *timer) {
        if (gPlatformIf->create_timer) {
            /* starts a session timer certain seconds delay when the
             * client id is not available. */
            unsigned int init_time = (gClientId && *gClientId) ? 0 : SESSION_TIMER_WAITING_TIME;
            *timer = gPlatformIf->create_timer(heartbeat_check, timer_param,
                                                       init_time, gSettings->heartbeat_interval);
        }
    }

    ccl_session_log(session, "INFO:", "ccl_session_start");

    return 0;
}

int ccl_session_stop(ccl_session_t *session)
{
    if (session == NULL) {
        return -1;
    }
    ccl_session_log(session, "INFO:", "ccl_session_stop");

    if (session->monitor != NULL) {
        ccl_monitor_suspend(session->monitor);
    }

    if (session->timer != NULL && !ccl_session_is_global(session)) {
        if (gPlatformIf->destroy_timer) {
            gPlatformIf->destroy_timer(session->timer);
            session->timer = NULL;
        }
    }

    return 0;
}

int ccl_session_attach_streamer(ccl_session_t *session, const ccl_player_t *player_interface, void *player_data)
{

    if (session == NULL) {
        return -1;
    }
    if (session->monitor != NULL) {
        session->monitor->pif = player_interface;
        session->monitor->data = player_data;
        // check if already its monitoring or not
        if (!session->monitor->is_monitoring && session->session_type == CCL_SESSION_VIDEO) {
            ccl_video_to_app_events_t *event = (ccl_video_to_app_events_t *) 
                gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
            if (event) {
                memset(event, 0, sizeof(ccl_video_to_app_events_t));
                event->name = ccl_strdup(CCL_V2E_VIDEO_ATTEMPT);
                event->fatal = -1;
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_attach_streamer: play attempt");
                send_video_events_to_eco(event, session);
            } else {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_attach_streamer - failed to create memory:%d",__LINE__);
            }
        }
        ccl_monitor_resume(session->monitor);
    }

    return 0;
}

int ccl_session_detach_streamer(ccl_session_t *session)
{
    if (session == NULL) {
        return -1;
    }

    if (session->monitor != NULL) {
        ccl_monitor_suspend(session->monitor);
    }

    return 0;
}

void ccl_session_log(ccl_session_t *session, const char *flag, const char* message)
{
    char *log;
    void *dequeued;

    ccl_console_log(CCL_LOG_LEVEL_INFO, "%s", message);

    if (session->log_queue == NULL) {
        session->log_queue = ccl_queue_create_size(MAX_LOG_QUEUE_SIZE);
        if (session->log_queue == NULL) {
            /* out of memory */
            return;
        }
    }

    /* this returns a newly allocated string */
    log = gProtocol->compose_log_message(session, flag, message);

    if (log == NULL) {
        return;
    }

    /* log will be freed when dequeued, so do not free here */
    dequeued = ccl_enqueue(session->log_queue, log);
    /* when the queue reached to the max size, it dequeues and enqueues the current one */
    if (dequeued != NULL) {
        gPlatformIf->mem_free(dequeued);
    }
}

int ccl_session_ad_start(ccl_session_t *session)
{
    if (session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_ad_start: null session");
        return -1;
    }
    if (session->session_type == CCL_SESSION_GLOBAL) {
        return -1;
    }
    if (session->monitor != NULL) {
        ccl_monitor_start_ad(session->monitor);
    }
    return 0;
}

int ccl_session_ad_end(ccl_session_t *session)
{
    if (session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_ad_end: null session");
        return -1;
    }
    if (session->session_type == CCL_SESSION_GLOBAL) {
        return -1;
    }
    if (session->monitor != NULL) {
        ccl_monitor_end_ad(session->monitor);
    }
    return 0;
}

int ccl_session_report_error(ccl_session_t *session, const char *error, int is_fatal)
{
    if (session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_set_error: null session");
        return -1;
    }
    if (session->session_type == CCL_SESSION_GLOBAL) {
        return -1;
    }
    if (error == NULL) {
        return -1;
    }

    ccl_session_error_event(session, error, is_fatal);
    return 0;
}

void ccl_session_set_bidid(ccl_session_t *session, const char *dck_value)
{
    if (NULL == session || session->session_type != CCL_SESSION_VIDEO ||
         NULL == dck_value || strlen(dck_value) == 0 ||
         strlen(dck_value) > CCL_BIDID_MAX_SIZE) {
        return;
    }

    /* Check if DCK value need to be updated */
    if (strlen(session->dck_value) == 0 || strcmp(session->dck_value, dck_value)) {
        /* Send DCK event and then update the value */
        ccl_session_dck_change_event(session, dck_value, session->dck_value);
        memset(session->dck_value, 0x00, sizeof(char) * CCL_BIDID_MAX_SIZE);
        memcpy(session->dck_value, dck_value, strlen(dck_value));
    }
}

int ccl_session_send_event_internal(ccl_session_t *session, const char *name, ccl_dictionary_t *attributes)
{
    if (session == NULL || name == NULL) {
        return CCL_ERROR;
    }

    ccl_session_custom_event(session, name, attributes);

    return CCL_SUCCESS;
}

void ccl_session_change_heartbeat_interval(unsigned int interval)
{

    if (gSettings == NULL) return;
    if (gSettings->heartbeat_interval == interval) return;
    gSettings->heartbeat_interval = interval;
    ccl_console_log(CCL_LOG_LEVEL_INFO, "updated the hearbeat interval=%d(ms)", interval);
    if (gPlatformIf->create_timer && gPlatformIf->destroy_timer) {
        int length = 0;
        ccl_session_t **list;
        list = ccl_session_get_sessions(&length);
        if (list) {
            int i;
            for (i = 0; i < length; i++) {
                if (!ccl_session_is_global(list[i]) && NULL != list[i]->timer) {
                    gPlatformIf->destroy_timer(list[i]->timer);
                    list[i]->timer = gPlatformIf->create_timer(heartbeat_check, list[i],
                                                            interval, interval);
                }
            }
            gPlatformIf->mem_free(list);
        }

        if (mGlobalTimer) {
            gPlatformIf->destroy_timer(mGlobalTimer);
            mGlobalTimer = gPlatformIf->create_timer(heartbeat_check, NULL,
                                                    interval, interval);
        }
    }
}

/*
 * Sends a session immediately.  This is a synchronized function.
 */
void ccl_session_send_heartbeat(ccl_session_t *session)
{
    if (ccl_queue_size(session->event_queue) > 0) {
            ccl_session_log(session, "INFO:", "ccl_session_send_heartbeat");
            heartbeat_send(session);
    }
}

/*
 * Send a heartbeat in another thread.
 */
void heartbeat_check(void *arg)
{
    ccl_session_t *session = (ccl_session_t *) arg;


    if (session == NULL) {
        if (NULL != mGlobalSession &&
            ccl_queue_size(mGlobalSession->event_queue) != 0) {
            heartbeat_send(mGlobalSession);
        }

        if (NULL != mGlobalSessionIPv4 &&
            ccl_queue_size(mGlobalSessionIPv4->event_queue) != 0) {
            heartbeat_send(mGlobalSessionIPv4);
        }

        if (NULL != mGlobalSessionIPv6 &&
            ccl_queue_size(mGlobalSessionIPv6->event_queue) != 0) {
            heartbeat_send(mGlobalSessionIPv6);
        }
    } else {
        heartbeat_send(session);
    }
}

static void http_response_func(int status, void *http_data,
                               const char *response, unsigned int response_length)
{
    char *local_buf = NULL;

    local_buf = (char *) gPlatformIf->mem_alloc(
		(unsigned long) (response_length+1));

    memcpy(local_buf, response, response_length);
    local_buf[response_length] = 0;

    if (mResponseLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(mResponseLock);
    }

    if (status == CCL_SUCCESS) {
        gProtocol->parse_response(local_buf, response_length);
    } else {
        unsigned int session_id = (unsigned int) (unsigned long int) http_data;
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "HTTP ERROR:[%d] [sid=%d] %s",
                        status, session_id, local_buf);
    }

    if (mResponseLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(mResponseLock);
    }

    gPlatformIf->mem_free(local_buf);
}
#endif /*!#ifndef BUILD_APP_ONLY*/

#ifndef BUILD_APP_ONLY
/*
 * Adds the hbinfo for current heartbeat in hbinfo queue
 */
static void add_hbinfos(ccl_session_t *session)
{
    /** If max hbinfo > 0 theb add the current HB info in hbinfo queue */
    if (session->max_hbinfos > 0) {
        ccl_dictionary_t *hbinfo = ccl_dictionary_create();
        unsigned int epoch_time = (unsigned int)gPlatformIf->epoch_time_ms();
        unsigned int seq_number = (session->heartbeat_number > 0) ? (session->heartbeat_number - 1 ): 0;

        ccl_dictionary_tput(hbinfo, "seq", CCL_NUMBER_TO_POINTER(seq_number), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_tput(hbinfo, "rtt", CCL_NUMBER_TO_POINTER(epoch_time), CCL_DICT_TYPE_NUMBER);
        ccl_dictionary_put(hbinfo, "err", BACKEND_RESPONSE_PENDING);

        ccl_enqueue(session->hbinfos_queue, hbinfo);
    }

    /** If hbinfo queue has more elements than remove the front element */
    if (ccl_queue_size(session->hbinfos_queue) > session->max_hbinfos) {
        ccl_dictionary_t *dict = (ccl_dictionary_t*) ccl_dequeue(session->hbinfos_queue);
        ccl_dictionary_destroy(dict);
    }
}

/*
 * Update HB Infos with the heartbeat response received.
 */
void ccl_session_update_hbinfos_with_response(unsigned int sessionId, int seq_num,
                                        const char *error, unsigned int time) {
    ccl_session_t *session = NULL;

    /** Obtain the session handle from session ID */
    if (sessionId > 0) {
        session = ccl_session_get(sessionId);
    }

    if (NULL == session)
        return;

    if (session->hbinfos_queue != NULL) {
        /** Check all the hbinfo entries and update accordingly */
        while(ccl_queue_size(session->hbinfos_queue) > 0) {
            /** Get the top hbinfo entry */
            ccl_dictionary_t *hbinfo = ccl_queue_get(session->hbinfos_queue);
            if(NULL == hbinfo)
                continue;

            void *pval = ccl_dictionary_tget(hbinfo, "seq");
            if (pval != NULL) {
                int hbinfo_seq_num = (int) CCL_POINTER_TO_NUMBER(pval);

                /** Check if hbinfo seq num is less than current response seq num, */
                /** then remove this entry                                         */
                if (hbinfo_seq_num < seq_num) {
                    ccl_dictionary_t *hbinfo1 = ccl_dequeue(session->hbinfos_queue);
                    ccl_dictionary_destroy(hbinfo1);
                } else if (hbinfo_seq_num == seq_num) {
                    /** If hbinfo is for the current response then update rtt and error */
                    ccl_dictionary_put(hbinfo, "err", error);

                    pval = ccl_dictionary_tget(hbinfo, "rtt");

                    /** Calculate the elapsed time for the HB send and response, then update */
                    unsigned int start_time = (unsigned int) CCL_POINTER_TO_NUMBER(pval);
                    unsigned int elapsed_time = time - start_time;
                    ccl_dictionary_tput(hbinfo, "rtt", CCL_NUMBER_TO_POINTER(elapsed_time), CCL_DICT_TYPE_NUMBER);

                    /** Break the loop as we have processed the hbinfos till current response */
                    break;
                }
            }
        }
    }
}

/**
 * Implementation of sending a heartbeat to the server.
 */
void heartbeat_send(ccl_session_t *session)
{
    char *request = NULL;
    unsigned int request_len;
    char url[CCL_BUFSIZE] = {0};
    unsigned int timeout  = 0;

    if (!session) {
        return;
    }

    if (!gPlatformIf->http_post_request) {
        return;
    }
    if(!gSettings) {
        return;
    }

    /* compose a heartbeat as a json string */
    request = gProtocol->compose_request(session);

    if (!request) {
        return;
    }

    request_len = (unsigned int) strlen(request);

    if (NULL != session && CCL_SESSION_GLOBAL_IPV4 == session->session_type) {
        snprintf(url, sizeof(url), "%s/%s", gIPv4_gateway_url, CCL_DEFAULT_GATEWAY_PATH);
    } else if (NULL != session && CCL_SESSION_GLOBAL_IPV6 == session->session_type) {
        snprintf(url, sizeof(url), "%s/%s", gIPv6_gateway_url, CCL_DEFAULT_GATEWAY_PATH);
    } else {
        snprintf(url, sizeof(url), "%s/%s", gSettings->gateway_url, CCL_DEFAULT_GATEWAY_PATH);
    }

    /* timeout should be either the half of the current
       heartbeat interval or 5000 ms */
    if(gSettings) {
        timeout = (gSettings->heartbeat_interval / 2);
    }
    timeout = (timeout < 5000) ? 5000 : timeout;

    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d request='%s'", session->session_id, request);

    gPlatformIf->http_post_request(url, "application/json",
                                   request, request_len, timeout,
                                   http_response_func,
                                   (void *) (unsigned long int) session->session_id);

    gPlatformIf->mem_free(request);
    add_hbinfos(session);
}
#endif /*!#ifndef BUILD_APP_ONLY*/

ccl_dictionary_t **ccl_session_flush_event_queue(ccl_session_t *session)
{
    ccl_dictionary_t **events = NULL;
    if (ccl_queue_size(session->event_queue) > 0) {
        void **equeue = NULL;
        int equeue_length = 0;
        equeue = ccl_queue_flush(session->event_queue, &equeue_length);
        if (equeue_length > 0) {
            events = (ccl_dictionary_t **) gPlatformIf->mem_alloc(
		sizeof(ccl_dictionary_t *) * (unsigned long) (equeue_length + 1));
            if (events != NULL) {
                int i;
                for (i = 0; i < equeue_length; i++) {
                    events[i] = (ccl_dictionary_t *) equeue[i];
                }
                events[i] = 0;
            }
            gPlatformIf->mem_free(equeue);
        }
    }
    return events;
}

char **ccl_session_flush_log_queue(ccl_session_t *session)
{
    char **logs = NULL;
    if (session->send_logs && ccl_queue_size(session->log_queue) > 0) {
        void **lqueue;
        int lqueue_length;
        lqueue = ccl_queue_flush(session->log_queue, &lqueue_length);
        if (lqueue_length > 0) {
            logs = (char **) gPlatformIf->mem_alloc(
		sizeof(char *) * (unsigned long) (lqueue_length + 1));
            if (logs != NULL) {
                int i;
                for (i = 0; i < lqueue_length; i++) {
                    logs[i] = (char *) lqueue[i];
                }
                logs[i] = 0;
            }
            gPlatformIf->mem_free(lqueue);
        }
    }
    return logs;
}

static void ccl_enqueue_event(ccl_queue_t *event_queue, ccl_dictionary_t *evt)
{
    void *old = ccl_enqueue(event_queue, evt);
    if (old) {
        ccl_dictionary_destroy((ccl_dictionary_t *) old);
    }
}

#ifndef BUILD_APP_ONLY
void ccl_session_app_backgrounded(void)
{
   ccl_session_info_t sInfo;
 
    if (!mGlobalSession) {
        sInfo.session_type = CCL_SESSION_GLOBAL;
        mGlobalSession = ccl_session_allocate(&sInfo, NULL);
        ccl_session_start(mGlobalSession);
    }

    ccl_session_send_event_internal(mGlobalSession, "App.Backgrounded", NULL);
}

void ccl_session_app_foregrounded(void)
{
   ccl_session_info_t sInfo;
 
    if (!mGlobalSession) {
        sInfo.session_type = CCL_SESSION_GLOBAL;
        mGlobalSession = ccl_session_allocate(&sInfo, NULL);
        ccl_session_start(mGlobalSession);
    }

    ccl_session_send_event_internal(mGlobalSession, "App.Foregrounded", NULL);
}

static int populate_pod_info (ccl_dictionary_t *dic, ad_type_t ad_type, ad_pod_info_t *pod_info)
{

    if (ad_type == CLIENT_SIDE)
    {
        ccl_dictionary_put (dic, "adType", "Client Side");
    }
    else {
        ccl_dictionary_put (dic, "adType", "Server Side");

    }

    if (pod_info != NULL )
    {
        if (pod_info->pod_index != -1 )
        {
            char aPodIndex [12];
            snprintf(aPodIndex, sizeof(aPodIndex),"%d", pod_info->pod_index);
            ccl_dictionary_put (dic, "podIndex", (char *)aPodIndex);

        }
        if (pod_info->pod_position <= POD_POSITION_Unknown )
        {
            ccl_dictionary_put (dic, "podPosition", (char *)aPodPosition[pod_info->pod_position]);
        }
        if (pod_info->pod_duration != -1 )
        {
            char aPodDuration [12];
            snprintf(aPodDuration, sizeof(aPodDuration),"%d", pod_info->pod_duration);
            ccl_dictionary_put (dic, "podDuration", (char *)aPodDuration);
        }
    }

    return CCL_SUCCESS;
}

int ccl_session_ad_break_started(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info)
{
    ccl_dictionary_t *dic = ccl_dictionary_create();

    populate_pod_info(dic,ad_type, pod_info);
    ccl_session_send_event(session, "Conviva.PodStart",dic);

    ccl_dictionary_destroy(dic);

    if ( ad_player == SEPARATE)
    {
        // If in-stream ads, get errors and bitrate, ignore player state
        // If out-of-stream ads in different player, same thing
        if (session->monitor->current_state != CCL_PLAYER_STATE_NOTMONITORED) {
            session->monitor->pooled_player_state = session->monitor->current_state;
        }
        notifier_set_player_state(session->monitor,CCL_PLAYER_STATE_NOTMONITORED);
        session->ignore_player_state = 1;
    } else if (( ad_type == CLIENT_SIDE ) && (ad_player == CONTENT))
    {
        // If out-of-stream ads in same player, ignore everything until adEnd
        if (session->monitor->current_state != CCL_PLAYER_STATE_NOTMONITORED) {
            session->monitor->pooled_player_state = session->monitor->current_state;
        }
        notifier_set_player_state(session->monitor,CCL_PLAYER_STATE_NOTMONITORED);
        session->ignore_player_state = 1;
        session->ignore_bitrate_and_resource = 1;
        session->ignore_framerate_and_duration = 1;
        session->ignore_error = 1;
    } else {
    } // should never happen

    ccl_session_ad_start(session);

    send_ad_events_to_eco(1, pod_info, ad_type, session);

    return  CCL_SUCCESS;

}

int ccl_session_ad_break_ended(ccl_session_t *session, ad_player_t ad_player, ad_type_t ad_type, ad_pod_info_t *pod_info)
{
    ccl_dictionary_t *dic = ccl_dictionary_create();

    populate_pod_info(dic,ad_type, pod_info);
    ccl_session_send_event(session, "Conviva.PodEnd",dic);

    ccl_dictionary_destroy(dic);
    if (ad_player == SEPARATE)
    {
        // If in-stream ads, get errors and bitrate, ignore player state
        // If out-of-stream ads in different player, same thing

        session->ignore_player_state = 0;
        notifier_set_player_state(session->monitor,session->monitor->pooled_player_state);
    } else if ((ad_type == CLIENT_SIDE) && (ad_player == CONTENT))
    {
        session->ignore_player_state = 0;
        notifier_set_player_state(session->monitor,session->monitor->pooled_player_state);

        session->ignore_bitrate_and_resource = 0;
        session->ignore_framerate_and_duration = 0;
        session->ignore_error = 0;
    } else {
    } // should never happen
    ccl_session_ad_end(session);

    send_ad_events_to_eco(0, pod_info, ad_type, session);

    return CCL_SUCCESS;
}

void ccl_session_playstate_change_event(ccl_session_t *session, ccl_player_state_t new_state, ccl_player_state_t old_state)
{
    ccl_dictionary_t *evt = gProtocol->compose_playstate_change_event(session, new_state, old_state);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d playstate_change_event:new_state=%d", session->session_id, new_state);
    ccl_enqueue_event(session->event_queue, evt);
    // send the playstate change only for video session
    if(session->session_type !=  CCL_SESSION_VIDEO) return;
    char *name = NULL;
    if (new_state == CCL_PLAYER_STATE_BUFFERING) {
        name = ccl_strdup(CCL_V2E_VIDEO_BUFFERING);
    } else if (new_state == CCL_PLAYER_STATE_PAUSED) {
        name = ccl_strdup(CCL_V2E_VIDEO_PAUSE);
    } else if (new_state == CCL_PLAYER_STATE_PLAYING) {
        name = ccl_strdup(CCL_V2E_VIDEO_PLAY);
    } else {
        return;
    }
    ccl_video_to_app_events_t *event =(ccl_video_to_app_events_t *) 
        gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (event) {
        memset(event, 0, sizeof(ccl_video_to_app_events_t));
        event->name = name;
        event->fatal = -1;
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_playstate_change_event - reporting play state change event to eco");
        send_video_events_to_eco(event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_playstate_change_event - failed to create memory:%d",__LINE__);
        if(name) gPlatformIf->mem_free(name);
    }
}

void ccl_session_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate)
{
    ccl_dictionary_t *evt = NULL;
    evt = gProtocol->compose_bitrate_change_event(session, newbitrate, oldbitrate);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d bitrate_change_event:newbitrate=%d", session->session_id, newbitrate);
    ccl_enqueue_event(session->event_queue, evt);

    // send the bitrate change only for video session
    if(session->session_type !=  CCL_SESSION_VIDEO) return;

    char *old_state = NULL, *new_state = NULL;
    if (oldbitrate > 0){
        cJSON *oldvalue = cJSON_CreateObject();
        cJSON_AddNumberToObject(oldvalue, "br",oldbitrate);
        old_state = cJSON_PrintUnformatted(oldvalue);
        cJSON_Delete(oldvalue);
    }

    if (newbitrate > 0){
        cJSON *newvalue = cJSON_CreateObject();
        cJSON_AddNumberToObject(newvalue, "br",newbitrate);
        new_state = cJSON_PrintUnformatted(newvalue);
        cJSON_Delete(newvalue);
    }

    ccl_video_to_app_events_t *event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (event) {
        memset(event, 0, sizeof(ccl_video_to_app_events_t));
        event->name = ccl_strdup(CCL_V2E_VIDEO_BR_SWITCH);
        event->old_state = old_state;
        event->new_state = new_state;
        event->fatal = -1;
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_bitrate_change_event - reporting bitrate change event to eco");
        send_video_events_to_eco(event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_bitrate_change_event - failed to create memory:%d",__LINE__);
        if(old_state) gPlatformIf->mem_free(old_state);
        if(new_state) gPlatformIf->mem_free(new_state);
    }
}

void ccl_session_pausejoin_change_event(ccl_session_t *session, int newstate, int oldstate)
{
    ccl_dictionary_t *evt = NULL;

    if (newstate == oldstate) return;
    evt = gProtocol->compose_pausejoin_change_event(session, newstate, oldstate);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d pausejoin_change_event:newpausejoin=%d", session->session_id, newstate);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_resource_change_event(ccl_session_t *session, const char *newresource, const char *oldresource)
{
    ccl_dictionary_t *evt = gProtocol->compose_resource_change_event(session, newresource, oldresource);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d resource_change_event:newresource=%s", session->session_id, newresource);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_cdn_name_change_event(ccl_session_t *session, const char *newcdn, const char *oldcdn)
{
    ccl_dictionary_t *evt = gProtocol->compose_cdn_name_change_event(session, newcdn, oldcdn);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d cdn_name_change_event:newcdn=%s", session->session_id, newcdn);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_asset_name_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    ccl_dictionary_t *evt = gProtocol->compose_asset_name_change_event(session, newname, oldname);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d asset_name_change_event:newname=%s", session->session_id, newname);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_tags_change_event(ccl_session_t *session, ccl_dictionary_t *newtags, ccl_dictionary_t *oldtags)
{
    ccl_dictionary_t *evt = gProtocol->compose_tags_change_event(session, newtags, oldtags);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d tags_change_event:", session->session_id);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_error_event(ccl_session_t *session, const char *error, int is_fatal)
{
    ccl_dictionary_t *evt = gProtocol->compose_error_event(session, error, is_fatal);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d error_change_event:error=%s", session->session_id, error);
    ccl_enqueue_event(session->event_queue, evt);

    // send the error event only for video session
    if(session->session_type !=  CCL_SESSION_VIDEO) return;

    ccl_video_to_app_events_t *event = (ccl_video_to_app_events_t *) 
        gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (event) {
        memset(event, 0, sizeof(ccl_video_to_app_events_t));
        event->name = ccl_strdup(CCL_V2E_VIDEO_ERROR);
        event->fatal = is_fatal;
        event->error = ccl_strdup(error);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_report_error: reporting error event to eco");
        send_video_events_to_eco(event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_report_error - failed to create memory:%d",__LINE__);
    }
}

void ccl_session_custom_event(ccl_session_t *session, const char *name, ccl_dictionary_t *event)
{
    cJSON *data = cat_util_dictionary_to_json(event);
    ccl_dictionary_t *evt = gProtocol->compose_custom_event(session, name, event);
    if (evt == NULL) {
        cJSON_Delete(data);
        return;
    }

    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d custom_event:name=%s", session->session_id, name);
    ccl_enqueue_event(session->event_queue, evt);

    // reporting the custom events to eco
    char *evt_name = NULL;
    if(session->session_type == CCL_SESSION_GLOBAL ) {
        evt_name = ccl_strdup(CCL_V2E_SDK_CUSTOM_EVENT);
    } else if (session->session_type == CCL_SESSION_VIDEO ) {
        evt_name = ccl_strdup(CCL_V2E_VIDEO_CUSTOM_EVENT);
    } else {
        cJSON_Delete(data);
        return;
    }
    char *event_attr_str = cJSON_PrintUnformatted(data);
    cJSON_Delete(data);

    if(event_attr_str) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_custom_event - attr_str:%s",event_attr_str);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_custom_event - null attr_str");
    }

    ccl_video_to_app_events_t *eco_event;
    eco_event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (eco_event) {
        memset(eco_event, 0, sizeof(ccl_video_to_app_events_t));
        eco_event->name = evt_name;
        eco_event->fatal = -1;
        eco_event->custom_event_name = ccl_strdup(name);
        eco_event->custom_event_data = event_attr_str;
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_custom_event: reporting sdk/video custom event to eco");
        send_video_events_to_eco(eco_event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_custom_event - failed to create memory:%d",__LINE__);
        gPlatformIf->mem_free(event_attr_str);
        if(evt_name) gPlatformIf->mem_free(evt_name);
    }
}

void ccl_session_end_event(ccl_session_t *session)
{
    ccl_dictionary_t *evt = gProtocol->compose_session_end_event(session);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d session_end_event", session->session_id);
    ccl_enqueue_event(session->event_queue, evt);

    // report the video end event
    if(session && session->session_type == CCL_SESSION_VIDEO) {
        ccl_video_to_app_events_t *event;
        event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
        if (event) {
            memset(event, 0, sizeof(ccl_video_to_app_events_t));
            event->name = ccl_strdup(CCL_V2E_VIDEO_END);
            event->fatal = -1;
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: ccl_session_end_event - reporting video end event to eco");
            send_video_events_to_eco(event, session);
        } else {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_end_event - failed to create memory:%d",__LINE__);
        }
    }
}

void ccl_session_video_width_change_event(ccl_session_t *session, int newwidth, int oldwidth)
{
  ccl_dictionary_t *evt = gProtocol->compose_video_width_change_event(session, newwidth, oldwidth);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d video_width_change_event:width=%d", session->session_id, newwidth);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_video_height_change_event(ccl_session_t *session, int newheight, int oldheight)
{
    ccl_dictionary_t *evt = gProtocol->compose_video_height_change_event(session, newheight, oldheight);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d video_height_change_event:height=%d", session->session_id, newheight);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_wifi_link_encryption_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    ccl_dictionary_t *evt = gProtocol->compose_wifi_link_encryption_change_event(session, newname, oldname);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d link_encryption_change_event:name=%s", session->session_id, (newname ? newname : ""));
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_wifi_ssid_change_event(ccl_session_t *session, const char *newssid, const char *oldssid)
{
    ccl_dictionary_t *evt = gProtocol->compose_wifi_ssid_change_event(session, newssid, oldssid);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d ssid_change_event:ssid=%s", session->session_id, (newssid ? newssid : ""));
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_network_connection_type_change_event(ccl_session_t *session, const char *newtype, const char *oldtype)
{
    ccl_dictionary_t *evt = gProtocol->compose_network_connection_type_change_event(session, newtype, oldtype);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d connection_type_change_event:type=%s", session->session_id, (newtype ? newtype : ""));
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_seek_event(ccl_session_t *session, int actiontype, int seektoposition)
{
    ccl_dictionary_t *evt = gProtocol->compose_seek_event(session, actiontype, seektoposition);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d seek_event:action=%d", session->session_id, actiontype);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_datasamples_event(ccl_session_t *session)
{
    ccl_dictionary_t *evt = gProtocol->compose_datasamples_event(session);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d datasamples_event", session->session_id);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_islive_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    ccl_dictionary_t *evt = gProtocol->compose_islive_change_event(session, newvalue, oldvalue);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d islive_change_event:type=%d", session->session_id, newvalue);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_content_length_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    ccl_dictionary_t *evt = gProtocol->compose_content_length_change_event(session, newvalue, oldvalue);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d content_length_event:type=%d", session->session_id, newvalue);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_average_bitrate_change_event(ccl_session_t *session, int newbitrate, int oldbitrate)
{
    ccl_dictionary_t *evt = NULL;
    evt = gProtocol->compose_average_bitrate_change_event(session, newbitrate, oldbitrate);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d average_bitrate_change_event:newbitrate=%d", session->session_id, newbitrate);
    ccl_enqueue_event(session->event_queue, evt);

    // send the bitrate change only for video session
    if(session->session_type !=  CCL_SESSION_VIDEO) return;

    char *old_state = NULL, *new_state = NULL;
    if (oldbitrate > 0){

        cJSON *oldvalue = cJSON_CreateObject();
        cJSON_AddNumberToObject(oldvalue, "avgbr",oldbitrate);
        old_state = cJSON_PrintUnformatted(oldvalue);
        cJSON_Delete(oldvalue);
    }
    if (newbitrate > 0){
        cJSON *newvalue = cJSON_CreateObject();
        cJSON_AddNumberToObject(newvalue, "avgbr",newbitrate);
        new_state = cJSON_PrintUnformatted(newvalue);
        cJSON_Delete(newvalue);
    }

    ccl_video_to_app_events_t *event;
    event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (event) {
        memset(event, 0, sizeof(ccl_video_to_app_events_t));
        event->name = ccl_strdup(CCL_V2E_VIDEO_BR_SWITCH);
        event->old_state = old_state;
        event->new_state = new_state;
        event->fatal = -1;
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_average_bitrate_change_event - reporting bitrate change event to eco");
        send_video_events_to_eco(event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: ccl_session_average_bitrate_change_event - failed to create memory:%d",__LINE__);
        if(old_state) gPlatformIf->mem_free(old_state);
        if(new_state) gPlatformIf->mem_free(new_state);
    }
}

void ccl_session_viewer_id_change_event(ccl_session_t *session, const char *newid, const char *oldid)
{
    ccl_dictionary_t *evt = gProtocol->compose_viewer_id_change_event(session, newid, oldid);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d viewer_id_change_event:newid=%s", session->session_id, newid);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_player_name_change_event(ccl_session_t *session, const char *newname, const char *oldname)
{
    ccl_dictionary_t *evt = gProtocol->compose_player_name_change_event(session, newname, oldname);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d player_name_change_event:newname=%s", session->session_id, newname);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_stream_url_change_event(ccl_session_t *session, const char *newurl, const char *oldurl)
{
    ccl_dictionary_t *evt = gProtocol->compose_stream_url_change_event(session, newurl, oldurl);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d stream_url_change_event:newurl=%s", session->session_id, newurl);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_CDNServerIP_change_event(ccl_session_t *session, const char *newCDNServerIP, const char *oldCDNServerIP)
{
    ccl_dictionary_t *evt = gProtocol->compose_CDNServerIP_change_event(session, newCDNServerIP, oldCDNServerIP);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d CDNServerIP_change_event:newCDNServerIP=%s", session->session_id, newCDNServerIP);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_efps_change_event(ccl_session_t *session, int newefps, int oldefps)
{
    ccl_dictionary_t *evt = NULL;
    evt = gProtocol->compose_efps_change_event(session, newefps, oldefps);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d compose_efps_change_event:newefps=%d", session->session_id, newefps);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_dropped_frame_total_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    ccl_dictionary_t *evt = gProtocol->compose_dropped_frame_total_change_event(session, newvalue, oldvalue);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d dropped_frame_total_change_event:newtotal=%d", session->session_id, newvalue);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_dropped_frame_count_change_event(ccl_session_t *session, int newvalue, int oldvalue)
{
    ccl_dictionary_t *evt = gProtocol->compose_dropped_frame_count_change_event(session, newvalue, oldvalue);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d dropped_frame_count_change_event:newcount=%d", session->session_id, newvalue);
    ccl_enqueue_event(session->event_queue, evt);
}

void ccl_session_dck_change_event(ccl_session_t *session, const char *newDckvalue, const char *oldDckvalue)
{
    ccl_dictionary_t *evt = gProtocol->compose_dck_change_event(session, newDckvalue, oldDckvalue);
    if (evt == NULL) {
        return;
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "sid=%d ccl_session_dck_change_event:newDckvalue=%s", session->session_id, newDckvalue);
    ccl_enqueue_event(session->event_queue, evt);
}

int ccl_session_set_video_size(ccl_session_t *session, int width, int height)
{
    if (session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_set_video_size: null session");
        return -1;
    }
    if (session->session_type == CCL_SESSION_GLOBAL) {
        return -1;
    }
    if (session->monitor == NULL) {
        return -1;
    }
    notifier_set_video_size(session->monitor, width, height);
    return 0;
}


int ccl_session_meta_data_change_event(ccl_session_t *session, ccl_dictionary_t *newData, ccl_dictionary_t *oldData) {

    ccl_dictionary_t *evt = gProtocol->compose_state_change_event_meta_data(session, newData, oldData);
    if (evt == NULL) {
        return 0;
    }

    send_content_info_events_to_eco(session, newData, oldData);

    ccl_enqueue_event(session->event_queue, evt);

    return 0;
}
int ccl_session_cal_sl_al_change_event(ccl_session_t *session, const char* key, void *newstate, void *oldstate) {

    if(oldstate == NULL )
	oldstate="";
    ccl_dictionary_t *evt = gProtocol->compose_cal_sl_al_change_event(session, key, newstate, oldstate);
    if (evt == NULL) {
        return 0;
    }
    ccl_enqueue_event(session->event_queue, evt);

    return 0;
}

/* Check for global / hinted global session */
int ccl_session_is_global(ccl_session_t *session)
{
    /* NULL Check */
    if (NULL == session) {
        return 0;
    }

    if (CCL_SESSION_GLOBAL == session->session_type ||
        CCL_SESSION_GLOBAL_IPV4 == session->session_type ||
        CCL_SESSION_GLOBAL_IPV6 == session->session_type) {

        /* If global session then return 1 i.e. true */
        return 1;
    }

    /* Default return i.e. non global session */
    return 0;
}
void send_content_info_events_to_eco(ccl_session_t *session, ccl_dictionary_t *newData, ccl_dictionary_t *oldData) {

    int new_count =0, old_count = 0;

    if (session && session->session_type == CCL_SESSION_VIDEO) {
        ccl_video_to_app_events_t *event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
        if (event) {
            memset(event, 0, sizeof(ccl_video_to_app_events_t));
            event->name = ccl_strdup(CCL_V2E_VIDEO_CONTENT_INFO);
            event->fatal = -1;

            int i = 0, num_list = 0, num_list2 = 0;
            ccl_entry_t **newList = NULL;
            ccl_entry_t **oldList = NULL;

            ccl_entry_t *oldListPtr = NULL;

            cJSON *newvalue = cJSON_CreateObject();
            cJSON *oldvalue = cJSON_CreateObject();

            newList = ccl_dictionary_entries(newData, &num_list);
            oldList = ccl_dictionary_entries(oldData, &num_list2);

            //Compare the New dictionary list with old dictionary list.

            for (i = 0; i < num_list; i++) {

                //Get Entry
                oldListPtr = oldList[i];

                if(!strcmp(oldListPtr->key , "lv")) { // handling boolean values
                    const void *tmp = ccl_dictionary_get(newData, oldListPtr->key);
                    int newIsLive =  CCL_POINTER_TO_NUMBER(tmp);
                    if (newIsLive == 1) {
                        cJSON_AddTrueToObject(newvalue, "lv");
                    }
                    if (newIsLive == 0) {
                        cJSON_AddFalseToObject(newvalue, "lv");
                    }

                    int oldIsLive =  CCL_POINTER_TO_NUMBER(oldList[i]->value);
                    if (oldIsLive == 1) {
                        cJSON_AddTrueToObject(oldvalue, "lv");
                    }
                    if (oldIsLive == 0) {
                        cJSON_AddFalseToObject(oldvalue, "lv");
                    }
                } else if(!strcmp(oldListPtr->key, "cl") || (!strcmp(oldListPtr->key, "efps")) || (!strcmp(oldListPtr->key, "br")) ||
                (!strcmp(oldListPtr->key, "avgbr")))  { // handling number values
                    int num_value =  CCL_POINTER_TO_NUMBER(oldListPtr->value);
                    if(num_value > 0) { //Avoid invalid values
                        cJSON_AddNumberToObject(oldvalue, oldListPtr->key, num_value);
                    }
                    void *tmp = ccl_dictionary_tget(newData, oldListPtr->key);
                    num_value =  CCL_POINTER_TO_NUMBER(tmp);
                    cJSON_AddNumberToObject(newvalue, oldListPtr->key, num_value);
                }
                else if(!strcmp(oldListPtr->key, "tags")) {  //Handling Tags.

                    //NewTags
                    ccl_dictionary_t *tempDict = (ccl_dictionary_t *)ccl_dictionary_tget(newData, "tags");
                    new_count = ccl_dictionary_size(tempDict);
                    if(new_count > 0) {
                        cJSON *tags = cat_util_dictionary_to_json(tempDict);
                        cJSON_AddItemToObject(newvalue, "tags",tags);
                    }

                    //OldTags
                    tempDict = (ccl_dictionary_t *)ccl_dictionary_tget(oldData, "tags");
                    old_count = ccl_dictionary_size(tempDict);
                    if(old_count > 0) {
                        cJSON *tags = cat_util_dictionary_to_json(tempDict);
                        cJSON_AddItemToObject(oldvalue, "tags",tags);
                    }
                }
                else { //Only for Strings
                    void *v = ccl_dictionary_tget(newData,oldListPtr->key);
                    if(strcmp((const char *)oldListPtr->value,"")) {
                        cJSON_AddStringToObject(oldvalue, oldListPtr->key, oldListPtr->value);
                    }
                    cJSON_AddStringToObject(newvalue, oldListPtr->key, v);
                }
            }

            if(cJSON_GetArraySize(oldvalue)) {
                char *old_str = cJSON_PrintUnformatted(oldvalue);
                if(old_str) {
                    event->old_state = old_str;
                }
            } else {
                ccl_console_log(CCL_LOG_LEVEL_INFO, "ss: send_content_info_events_to_eco - no old state value");
            }

            if(cJSON_GetArraySize(newvalue)) {
                char *new_str = cJSON_PrintUnformatted(newvalue);
                if(new_str) {
                    event->new_state = new_str;
                }
            } else {
                ccl_console_log(CCL_LOG_LEVEL_INFO, "ss: send_content_info_events_to_eco - no new state value");
            }
            cJSON_Delete(oldvalue);
            cJSON_Delete(newvalue);
            //Free entries
            if(num_list > 0) {
                gPlatformIf->mem_free(newList);
            }
            if(num_list2 > 0) {
                gPlatformIf->mem_free(oldList);
            }

            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: send_content_info_events_to_eco - reporting content info event to eco");
            send_video_events_to_eco(event, session);
        } else {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: send_content_info_events_to_eco - failed to create memory:%d",__LINE__);
        }
    }
}
void send_ad_events_to_eco(int flag, ad_pod_info_t *pod_info, ad_type_t ad_type, ccl_session_t *session) {

    ccl_video_to_app_events_t *event;

    if (session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "send_ad_events_to_eco: null session");
        return;
    }
    if (session->session_type == CCL_SESSION_GLOBAL) {
        return;
    }
    if (session->monitor == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "send_ad_events_to_eco: null session");
        return;
    }

    event = (ccl_video_to_app_events_t *) gPlatformIf->mem_alloc(sizeof(ccl_video_to_app_events_t));
    if (event) {
        memset(event, 0, sizeof(ccl_video_to_app_events_t));
        cJSON *event_data = cJSON_CreateObject();
        if(flag == 1) {
            event->name = ccl_strdup(CCL_V2E_AD_START);
            event->custom_event_name = ccl_strdup("PodStart");
        } else if(flag == 0) {
            event->name = ccl_strdup(CCL_V2E_AD_END);
            event->custom_event_name = ccl_strdup("PodEnd");
        }
        event->fatal = -1;
        if (ad_type == CLIENT_SIDE){
            cJSON_AddStringToObject(event_data, "adType", "Client Side");
        }
        else {
            cJSON_AddStringToObject (event_data, "adType", "Server Side");
        }
        if (pod_info->pod_position <= POD_POSITION_Unknown )
        {
            cJSON_AddStringToObject (event_data, "podPosition", (char *)aPodPosition[pod_info->pod_position]);
        }

        char *event_data_str = cJSON_PrintUnformatted(event_data);
        cJSON_Delete(event_data);
        event->custom_event_data = event_data_str;

        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "ss: send_ad_events_to_eco: reporting ad start/end to eco");
        send_video_events_to_eco(event, session);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ss: send_ad_events_to_eco - failed to create memory:%d",__LINE__);
    }

}
void send_video_events_to_eco(ccl_video_to_app_events_t *event_info, ccl_session_t *session) {

    void *value;

    cJSON *video_event = cJSON_CreateObject();

    if(session == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"ss: send_video_events_to_eco - session is null - ignoring further");
        return;
    }
    if (event_info == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"ss: send_video_events_to_eco - event_info is null - ignoring further");
        return;
    }

    // This scenario should not happen
    if(event_info->name == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"ss: send_video_events_to_eco -  event name is empty - ignoring further");
        return;
    }
    
    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"ss: send_video_events_to_eco event:%s",event_info->name);

    // common fields across all events
    cJSON_AddStringToObject(video_event, "name", event_info->name);
    gPlatformIf->mem_free(event_info->name);

    value = (void *) (gClientId[0] ? gClientId : "0");
    cJSON_AddStringToObject(video_event, "clid", value);

    cJSON_AddNumberToObject(video_event, "iid", gPlayerInstanceId);

    if (gPlatformIf->epoch_time_ms) {
        cJSON_AddNumberToObject(video_event, "st", gPlatformIf->epoch_time_ms() - session->starttime);
    }
    double sst = (double) session->starttime;
    cJSON_AddNumberToObject(video_event, "sst", sst);

    cJSON_AddNumberToObject(video_event, "sid", session->session_id);

    // Info needed for all events except sdk.custom_event
    if (strcmp(event_info->name, CCL_V2E_SDK_CUSTOM_EVENT)) {
        if(session->asset_name) {
            cJSON_AddStringToObject(video_event, "an", session->asset_name);
        }
        if (session->player_name) {
            cJSON_AddStringToObject(video_event, "pn", session->player_name);
        }
        if (session->content_length >= 0) {
            cJSON_AddNumberToObject(video_event, "cl", session->content_length);
        }
        if (session->is_live == 0) {
            cJSON_AddFalseToObject(video_event, "lv");
        }
        if (session->is_live == 1) {
            cJSON_AddTrueToObject(video_event, "lv");
        }
        if (session->tags) {
            cJSON *tags_json = cat_util_dictionary_to_json(session->tags);
            char *tags_json_str = cJSON_PrintUnformatted(tags_json);
            cJSON_AddStringToObject(video_event, "tags", tags_json_str);
            cJSON_Delete(tags_json);
            if (tags_json_str) gPlatformIf->mem_free(tags_json_str);
        }
        if (session->viewer_id) {
            cJSON_AddStringToObject(video_event, "vid", session->viewer_id);
        }
        if (session->stream_url) {
            cJSON_AddStringToObject(video_event, "url",session->stream_url);
        }
        if (gProtocol->platform_metadata->framework_name[0]) {
            cJSON_AddStringToObject(video_event, "fw", gProtocol->platform_metadata->framework_name);
        }
        if (gProtocol->platform_metadata->framework_version[0]) {
            cJSON_AddStringToObject(video_event, "fwv", gProtocol->platform_metadata->framework_version);
        }
    }

    // Info needed only for bitrate switch
    if (!strcmp(event_info->name, CCL_V2E_VIDEO_BR_SWITCH)) {
        if (session->monitor) {
            if (session->monitor->bitrate != -1) {
                cJSON_AddNumberToObject(video_event, "br", session->monitor->bitrate);
            }
            if (session->monitor->average_bitrate != -1) {
                cJSON_AddNumberToObject(video_event, "avgbr", session->monitor->average_bitrate);
            }
        }
    }

    // specific fields for different events, handled in the caller side
    if (event_info->custom_event_data != NULL) {
        cJSON_AddStringToObject(video_event, "ced", event_info->custom_event_data);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, " ss: send_video_events_to_eco - custom_event_data:%s",event_info->custom_event_data);
        gPlatformIf->mem_free(event_info->custom_event_data);
    }
    if (event_info->custom_event_name != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, " ss: send_video_events_to_eco - custom_event_name:%s",event_info->custom_event_name);
        cJSON_AddStringToObject(video_event, "cen", event_info->custom_event_name);
        gPlatformIf->mem_free(event_info->custom_event_name);
    }
    if(event_info->error != NULL) {
        cJSON_AddStringToObject(video_event, "err", event_info->error);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, " ss: send_video_events_to_eco - error:%s",event_info->error);
        gPlatformIf->mem_free(event_info->error);
    }
    if (event_info->fatal == 0) {
        cJSON_AddFalseToObject(video_event, "ft");
    }
    if (event_info->fatal == 1) {
        cJSON_AddTrueToObject(video_event, "ft");
    }
    if(event_info->old_state != NULL) {
        cJSON_AddStringToObject(video_event, "oldsc", event_info->old_state);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, " ss: send_video_events_to_eco - old state:%s",event_info->old_state);
        gPlatformIf->mem_free(event_info->old_state);
    }
    if(event_info->new_state != NULL) {
        cJSON_AddStringToObject(video_event, "newsc", event_info->new_state);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, " ss: send_video_events_to_eco - new state:%s",event_info->new_state);
        gPlatformIf->mem_free(event_info->new_state);
    }
    cat_report_video_events(video_event);

    gPlatformIf->mem_free(event_info);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"ss: send_video_events_to_eco --");

}
#endif/*!#ifndef BUILD_APP_ONLY*/
