#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "app_tracker.h"
#include "queue.h"
#include "app_constants.h"
#include "app_utils.h"
#include "remote_config.h"

#define MAX_EVENT_QUEUE_SIZE 128
#define MAX_LOG_QUEUE_SIZE   32
#define CAT_QUEUE_POLL_INTERVAL 200 // in Milliseconds

#define IS_VALID_STRING(str) ((str) != NULL && (str)[0] != '\0' && strcmp((str), " ") != 0)


extern ccl_platform_t *gPlatformIf;

void *gCatEventQueue = NULL;
static void *gCatQueueLock = NULL;
extern void *gGlobalVarLock;

extern char *gAppGwUrl;

int gAppPaused = 0;

/* mutex for eco enable */
void *gCatFeatureLock = NULL;

/* mutex for remote config */
void *gCatRcLock = NULL;


/** Global phb timer */
static void *gCatPhbTimer = NULL;

/** Global rc timer */
static void *gCatRcTimer = NULL;

/** Event Handler thread */
static void *gCatEventHandler = NULL;

cat_screen_view_info_t *gScreenInfo = NULL;

cat_app_info_t gAppInfo;

void cat_phb_task();
void cat_rc_fetch_task();
void cat_event_handler();
void cat_queue_post_event(void *event_info);

extern void handle_app_events(void *evt);



int cat_create_app_tracker(const char* app_name, const char* user_id)
{
    uint64_t cur_time = 0;
    int clid_update = 0;

    cJSON_Hooks hooks1 = {gPlatformIf->mem_alloc, gPlatformIf->mem_free};
    cJSON_InitHooks(&hooks1);

    if (cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker - tracker is already initialised");
        return CAT_SUCCESS;
    }

    if (gPlatformIf->mutex_init) {
        gCatQueueLock = gPlatformIf->mutex_init();
        if (!gCatQueueLock) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker- failed to initialize mutex lock for internal queue");
            return CAT_MUTEX_ERROR;
        }
        gGlobalVarLock = gPlatformIf->mutex_init();
        if (!gGlobalVarLock) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker- failed to initialize mutex lock for global lock");
            return CAT_MUTEX_ERROR;
        }
        gCatFeatureLock = gPlatformIf->mutex_init();
        if (!gCatFeatureLock) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker- failed to initialize mutex lock for feature lock");
            return CAT_MUTEX_ERROR;
        }
        gCatRcLock = gPlatformIf->mutex_init();
        if (!gCatRcLock) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker- failed to initialize mutex lock for rc lock");
            return CAT_MUTEX_ERROR;
        }
    }

    // Create the queue for the event posting.
    if (gCatEventQueue == NULL){
        gCatEventQueue = ccl_queue_create();
        if (gCatEventQueue == NULL) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker- failed to create event queue");
            return CAT_MEMORY_ERROR;
        }
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // assign app name and user id
    gAppId = ccl_strdup(app_name);

    if(gClientId == NULL || gClientId[0] == '\0') {
        char *clid;
        clid = cat_util_generate_clid();
        if(clid != NULL) {
            ccl_console_log(CCL_LOG_LEVEL_INFO, "at:cat_create_app_tracker- clid is null, generating one");
            snprintf(gClientId, CCL_MAX_CLIENT_ID_LENGTH, "%s", clid);
            clid_update = 1;
		    gPlatformIf->mem_free(clid);
        }
    }
    gScreenInfo = (cat_screen_view_info_t *) gPlatformIf->mem_alloc(sizeof(cat_screen_view_info_t));
    if (gScreenInfo == NULL) {
        if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
            gPlatformIf->mutex_unlock(gGlobalVarLock);
        }
        return CAT_MEMORY_ERROR;
    }
    memset(gScreenInfo, 0, sizeof(cat_screen_view_info_t));

    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }

    // create memory only when it is NULL
    if(gRemoteConfig == NULL) {
        gRemoteConfig = cat_util_get_default_config();
        if (gRemoteConfig == NULL) {
            if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
                gPlatformIf->mutex_unlock(gCatRcLock);
            }
            return CAT_MEMORY_ERROR;
        }
    }

    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }

    cat_util_configure_app_gw_url();

    // Store the new client id
    if (clid_update == 1) {
        ccl_save_data();
        ccl_create_hinted_global_session();
    }

    if(user_id != NULL) {
        cat_set_user_id(user_id);
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // Create timer for periodic heartbeat if enabled
    if(cat_util_get_phb_enable() && !gCatPhbTimer){
        int interval = cat_util_get_phb_interval();
        int delay = cat_util_get_phb_delay();
        if (gPlatformIf->create_timer) {
            gCatPhbTimer = gPlatformIf->create_timer(cat_phb_task, NULL,
                delay, interval);
            if (gCatPhbTimer == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_create_app_tracker - failed to create phb timer");
                return CAT_TIMER_ERROR;
            }
        }
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
     // Create timer for remote config fetch
    uint64_t last_rc_fetch = cat_util_get_last_rc_update_time();
    uint64_t cri = cat_util_get_rc_cri();
    int delay = 0;
    if(cri > (cur_time-last_rc_fetch)) {
        delay = cri - (cur_time-last_rc_fetch);
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_create_app_tracker - cur time:%" PRIu64,cur_time);
    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_create_app_tracker - cri:%" PRIu64 "and delay:%d",cri,delay);
    if (gPlatformIf->create_timer) {
        gCatRcTimer = gPlatformIf->create_timer(cat_rc_fetch_task, NULL,
            delay, cri);
        if (gCatRcTimer == NULL) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_create_app_tracker - failed to create rc fetch timer");
            return CAT_TIMER_ERROR;
        }
    }
    
    // Create the event handler timer to handle events.
    if (gPlatformIf->create_timer) {
        gCatEventHandler = gPlatformIf->create_timer(cat_event_handler, NULL,
            0, CAT_QUEUE_POLL_INTERVAL);
        if (gCatEventHandler == NULL) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_create_app_tracker - failed to create event Handler timer");
            return CAT_TIMER_ERROR;
        }
    }

    // trigger the app init event.
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_create_app_tracker - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }
    event_info->evt_type = CAT_INT_EVT_APP_INIT;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = NULL;
    cat_queue_post_event(event_info);

    cat_util_set_init_flag(1);

    return CAT_SUCCESS;
}

void cat_queue_post_event(void *event_info) {

    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_queue_post_event ++");

    if (gCatQueueLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatQueueLock);
    }
    void *old = ccl_enqueue(gCatEventQueue, (void*)event_info);

    if (gCatQueueLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatQueueLock);
    }
    if (old) {
        // FUTURE - ideally this scenario should not happen, if comes, increase the queue size/consuming speed.
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_queue_post_event - event querue is full, deleting first entry");
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_queue_post_event --");
}

void cat_start_phb_timer()
{
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // Start the timer
    if(gCatPhbTimer == NULL) {
        int interval = cat_util_get_phb_interval();
        int delay = cat_util_get_phb_delay();
        if (gPlatformIf->create_timer) {
            gCatPhbTimer = gPlatformIf->create_timer(cat_phb_task, NULL,
                delay, interval);
            if (gCatPhbTimer == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_start_phb_timer - failed to create phb timer");
            }
        }
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    return;
}
void cat_stop_phb_timer()
{
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // destroy the app timer
    if (gPlatformIf->destroy_timer && gCatPhbTimer) {
        gPlatformIf->destroy_timer(gCatPhbTimer);
        gCatPhbTimer = NULL;
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
}

/**
 * pause the app tracker
 */
int cat_pause_tracker(void)
{
    // app not initialized
    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_pause_tracker - tracker is not started");
        return CAT_ERROR;
    } else if(gAppPaused){
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_pause_tracker: app tracker is already paused");
    } else {
        gAppPaused = 1;
        // stop phb timer
        cat_stop_phb_timer();
    }
    return CAT_SUCCESS;
}

/**
 * resume the app tracker
 */
int cat_resume_tracker(void)
{
    // app not initialized
    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_resume_tracker - tracker is not started");
        return CAT_ERROR;
    }else if(!gAppPaused){
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_resume_tracker: app tracker is not paused");
    } else {
        gAppPaused = 0;
        // start phb timer
        cat_start_phb_timer();
    }
    return CAT_SUCCESS;
}

void cat_http_get_response(int status,const char *response, unsigned int response_length)
{
    // TODO add exponential retry based on status
    // set the last rc update epoch
    if (status == 0) {
        if (gPlatformIf->epoch_time_ms) {
            cat_util_set_last_rc_update_time(gPlatformIf->epoch_time_ms());
            ccl_save_data();
        }
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "\n HTTP GET RESPONSE - status: %d length:%d \n",
        status, response_length);
    if(!response) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_http_get_response - response is empty");
        return;
    }

    cat_event_info_t *event_info;
    char* remote_config = ccl_strdup(response);

    // post internal event for the phb
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_http_get_response - failed to create memory for event_info");
        if(remote_config) gPlatformIf->mem_free(remote_config);
        return;
    }
    event_info->evt_type = CAT_INT_EVT_RC_UPDATE;
    event_info->evt_data = (void*) remote_config;
    cat_queue_post_event(event_info);
}

// Delay is added here aswell
void cat_reset_phb_timer(int enable, int new_interval_s, int delay_s){

    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_reset_phb_timer - enable:%d new_interval:%d and delay:%d",enable,new_interval_s, delay_s);
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // delete the previous timer
    if (gPlatformIf->destroy_timer && gCatPhbTimer) {
        gPlatformIf->destroy_timer(gCatPhbTimer);
        gCatPhbTimer = NULL;
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_reset_phb_timer  - deleted previous Timer");
    }
    if (enable) {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_reset_phb_timer - reseting previous timer");
        uint64_t interval_ms = new_interval_s*1000; // convert to milliseconds
        uint64_t delay_ms = delay_s*1000; // converting to ms
        if (gPlatformIf->create_timer) {
            gCatPhbTimer = gPlatformIf->create_timer(cat_phb_task, NULL,
                delay_ms, interval_ms);
            if (gCatPhbTimer == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_reset_phb_timer - failed to reset phb timer");
            }
        }
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    return;
}

void cat_reset_rc_fetch_timer(int new_interval_mn){

    // delete the previous timer 
    if (gPlatformIf->destroy_timer && gCatRcTimer) {
        gPlatformIf->destroy_timer(gCatRcTimer);
        gCatRcTimer = NULL;
    }
    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_reset_rc_fetch_timer - tracker is not started - no need to fetch\n");
        return;
    }

    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_reset_rc_fetch_timer - reseting previous timer");

    // calculate the next rc fetch time and interval
    uint64_t last_rc_fetch = cat_util_get_last_rc_update_time();
    uint64_t interval_ms = new_interval_mn*60*1000; // convert to milliseconds
    uint64_t cur_time = 0;
    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
    uint64_t delay = (last_rc_fetch + interval_ms) - cur_time;
    if (gPlatformIf->create_timer) {
        gCatRcTimer = gPlatformIf->create_timer(cat_rc_fetch_task, NULL,
            delay, interval_ms);
        if (gCatRcTimer == NULL) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_reset_rc_fetch_timer - failed to reset rc fetch timer");
            return;
        }
    }
}

// Trigger Periodic heartbeat
void cat_phb_task(){

    uint64_t cur_time = 0;
    cat_event_info_t *event_info;

    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
    // post internal event for the phb
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_phb_task - failed to create memory for event_info");
        return;
    }
    event_info->evt_type = CAT_INT_EVT_PHB;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = NULL;
    cat_queue_post_event(event_info);
}

void cat_rc_fetch_task(){
    // rc fetch
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_rc_fetch_task ++");
    if(!cat_util_get_rc_fetch_status()) {
        cat_util_set_rc_fetch_status(1);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_rc_fetch_task - fetching remote config");
        char rc_url[CAT_MAX_RC_URL_LENGTH] = {0};
        snprintf(rc_url,CAT_MAX_RC_URL_LENGTH, "%s/%s/%s/%s/remote_config.json",
            CAT_APP_RC_FETCH_BASE,
            CAT_APP_RC_PLATFORM,
            gCustomerKey,
            CCL_VERSION);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_rc_fetch_task rc_fetch url:%s", rc_url);
        gPlatformIf->http_get_request(rc_url, cat_http_get_response);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_rc_fetch_task - already rc fetch is in progress");
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_rc_fetch_task --");
}


void cat_event_handler(){

    void *internal_evt = NULL;
    int queue_size;

    if (gCatQueueLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatQueueLock);
    }

    while(ccl_queue_size(gCatEventQueue) > 0) {
        internal_evt = NULL;
        
        // Read the Queue
        if (gCatEventQueue){
            internal_evt = ccl_queue_get(gCatEventQueue);
            queue_size = ccl_queue_size(gCatEventQueue);
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_event_handler - queue size :%d",queue_size);
        }

        if (internal_evt != NULL) {
            internal_evt = ccl_dequeue(gCatEventQueue);
            // Call event handler to handle the further
            handle_app_events(internal_evt);
        }
    }
    if (gCatQueueLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatQueueLock);
    }
}

void cat_destroy_tracker()
{
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_destroy_tracker ++");

    cat_util_set_init_flag(0);

    // destroy the app timer
    if (gPlatformIf->destroy_timer && gCatEventHandler) {
        gPlatformIf->destroy_timer(gCatEventHandler);
        gCatEventHandler = NULL;
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    if (gPlatformIf->destroy_timer && gCatPhbTimer) {
        gPlatformIf->destroy_timer(gCatPhbTimer);
        gCatPhbTimer = NULL;
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    if (gPlatformIf->destroy_timer && gCatRcTimer) {
        gPlatformIf->destroy_timer(gCatRcTimer);
        gCatRcTimer = NULL;
    }

    if (gCatQueueLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatQueueLock);
    }
    if (gCatEventQueue) {
        int size = 0,i;
        void **queue_entries = ccl_queue_flush(gCatEventQueue, &size);
            if (queue_entries) {
                for (i = 0; i < size; i++) {
                    gPlatformIf->mem_free((cat_event_info_t *) queue_entries[i]);
		            queue_entries[i] = NULL;
                }
                gPlatformIf->mem_free(queue_entries);
		        queue_entries = NULL;
            }
        ccl_queue_destroy(gCatEventQueue);
        gCatEventQueue = NULL;
    }
    if (gCatQueueLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatQueueLock);
    }

    if (gScreenInfo){
        if (gScreenInfo->screen_title) gPlatformIf->mem_free(gScreenInfo->screen_title);
        if (gScreenInfo->prev_screen_title) gPlatformIf->mem_free(gScreenInfo->prev_screen_title);
        if (gScreenInfo->screen_id) gPlatformIf->mem_free(gScreenInfo->screen_id);
        if (gScreenInfo->prev_screen_id) gPlatformIf->mem_free(gScreenInfo->prev_screen_id);
        if (gScreenInfo->screen_type) gPlatformIf->mem_free(gScreenInfo->screen_type);
        if (gScreenInfo->prev_screen_type) gPlatformIf->mem_free(gScreenInfo->prev_screen_type);
        if (gScreenInfo->transition_type) gPlatformIf->mem_free(gScreenInfo->transition_type);
        gPlatformIf->mem_free(gScreenInfo);
        gScreenInfo = NULL;
    }

    if (gAppId){
        gPlatformIf->mem_free( gAppId);
        gAppId = NULL;
    }

    if(gUserId) {
        gPlatformIf->mem_free(gUserId);
        gUserId = NULL;
    }
    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }

    // free gRemoteConfig Memory
    cat_util_rc_release_memory(gRemoteConfig);
    if(gRemoteConfig){
        gPlatformIf->mem_free(gRemoteConfig);
        gRemoteConfig = NULL;
    }
    if(gJsonRemoteConfig) {
        gPlatformIf->mem_free(gJsonRemoteConfig);
        gJsonRemoteConfig = NULL;
    }

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }

    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_lock(gCatFeatureLock);
    }
    if(gAppGwUrl) {
        gPlatformIf->mem_free(gAppGwUrl);
        gAppGwUrl = NULL;
    }
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_unlock(gCatFeatureLock);
    }

    if (gPlatformIf->mutex_init && gCatQueueLock) {
        gPlatformIf->mutex_destroy(gCatQueueLock);
        gCatQueueLock = NULL;
    }

    if (gPlatformIf->mutex_init && gGlobalVarLock) {
        gPlatformIf->mutex_destroy(gGlobalVarLock);
        gGlobalVarLock = NULL;
    }

    if (gPlatformIf->mutex_init && gCatFeatureLock) {
        gPlatformIf->mutex_destroy(gCatFeatureLock);
        gCatFeatureLock = NULL;
    }

    if (gPlatformIf->mutex_init && gCatRcLock) {
        gPlatformIf->mutex_destroy(gCatRcLock);
        gCatRcLock = NULL;
    }
    
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_destroy_tracker --");
}

int cat_set_user_id(const char* uid)
{
    if(!uid || uid[0] =='\0' || (strlen(uid)> CAT_MAX_USER_ID_LENGTH)) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_user_id - invalid user ID");
        return CAT_INPUT_ERROR;
    }

    // post the set user id.
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_user_id - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }

    ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_set_user_id - posting to queue");
    event_info->evt_type = CAT_EXT_SET_UID;
    event_info->evt_data = (void*) ccl_strdup(uid);
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;
}

/// This function is used to send Eco Event
/// Events have a name and a list of key value pairs as event attributes.
int cat_send_custom_event(const char *name, ccl_dictionary_t *attributes)
{
    uint64_t cur_time = 0;
    cJSON *json = NULL;

    if (!cat_util_get_init_flag()) {
        fprintf(stderr, "ERROR: at:cat_send_custom_event: tracker is not started \n");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_send_custom_event: app tracker is paused");
        return CAT_ERROR;
    }
    if(cat_util_is_event_blocked(name)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at:cat_send_custom_event: %s is blocked in RC",name);
        return CAT_SUCCESS;
    }
    if (name == NULL || name[0] == '\0') {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_send_custom_event: invalid custom event name");
        return CAT_ERROR;
    }

    if(attributes && ccl_dictionary_size(attributes) > 0) {
        json = cat_util_dictionary_to_json(attributes);
        char *jsonStr = cJSON_PrintUnformatted(json);
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at:cat_send_custom_event: cJSON data:%s",jsonStr);
        gPlatformIf->mem_free(jsonStr);
    }
    else {
        json = cJSON_CreateObject();
        ccl_console_log(CCL_LOG_LEVEL_WARN, "at:cat_send_custom_event: Empty attributes, still sending event");
    }

    // post the custom event.
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_send_custom_event - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }
    cat_custom_event_info_t *custom_event_info = (cat_custom_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_custom_event_info_t));
    if (!custom_event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_send_custom_event - failed to create memory for custom_event_info");
        gPlatformIf->mem_free(event_info);
        return CAT_MEMORY_ERROR;
    }
    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }

    custom_event_info->name = ccl_strdup(name);
    custom_event_info->data = json;
    
    event_info->evt_type = CAT_EXT_EVT_CUSTOM;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void*) custom_event_info;
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;
}

int cat_track_screen_view(cat_screen_info_t *screen_info)
{
    uint64_t cur_time = 0;

    if (!cat_util_get_init_flag()) {
        fprintf(stderr, "ERROR: at:cat_track_screen_view: tracker is not started \n");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_track_screen_view: app tracker is paused");
        return CAT_ERROR;
    }
    if(!cat_util_get_screen_view_enable()) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "cat_track_screen_view: screen view is not enabled in RC");
        return CAT_SUCCESS;
    }

    if (!screen_info->screen_name || (strcmp(screen_info->screen_name,"") == 0) || (strlen(screen_info->screen_name) > CCL_APP_MAX_SCREEN_NAME_LEN)) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_track_screen_view: invalid screen name");
        return CAT_ERROR;
    }

    // post the custom event.
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_screen_view - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }
    cat_screen_info_t *screen_view_event_info = (cat_screen_info_t *) gPlatformIf->mem_alloc(sizeof(cat_screen_info_t));
    if (!screen_view_event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_screen_view - failed to create memory for screen_view_event_info");
        gPlatformIf->mem_free(event_info);
        return CAT_MEMORY_ERROR;
    }
    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }

    memset(screen_view_event_info, 0, sizeof(cat_screen_info_t));
    screen_view_event_info->screen_name = ccl_strdup(screen_info->screen_name);
    if(screen_info->screen_type != NULL && screen_info->screen_type[0] != '\0') {
        screen_view_event_info->screen_type = ccl_strdup(screen_info->screen_type);
    }
    if(screen_info->screen_transition_type != NULL && screen_info->screen_transition_type[0] != '\0') {
        screen_view_event_info->screen_transition_type = ccl_strdup(screen_info->screen_transition_type);
    }
    if(screen_info->load_start > 0 && screen_info->load_start < screen_info->load_end ) {
        screen_view_event_info->load_start = screen_info->load_start;
        screen_view_event_info->load_end = screen_info->load_end;
    } else {
        screen_view_event_info->load_start = 0;
        screen_view_event_info->load_end = 0;
    }

    event_info->evt_type = CAT_EXT_EVT_SCREEN_VIEW;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void*) screen_view_event_info;
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;

}

void cat_report_video_events(cJSON* arg)
{
    uint64_t cur_time = 0;
    cat_event_info_t *event_info;
    ccl_console_log(CCL_LOG_LEVEL_INFO, "at:cat_report_video_events++");

    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_report_video_events: app tracker is paused");
        cJSON_Delete(arg);
        return;
    }
    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_report_video_events - tracker is not started");
        cJSON_Delete(arg);
        return;
    }

    cJSON *name = cJSON_GetObjectItem(arg, "name");
    if (cJSON_IsString(name)) {
        if(name->valuestring != NULL) {
            if(cat_util_is_event_blocked(name->valuestring)) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_report_video_events: %s is blocked in RC",name->valuestring);
                cJSON_Delete(arg);
                return;
            }
        } else {
            // this log will not come, if prints, check the v2a event formation
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_report_video_events - event name is missing in v2a event");
        }
    }

    // post the custom event.
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_report_video_events - failed to create memory for event_info");
        cJSON_Delete(arg);
        return;
    }
    cat_custom_event_info_t *video_event_info = (cat_custom_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_custom_event_info_t));
    if (!video_event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_report_video_events - failed to create memory for video event_info");
        gPlatformIf->mem_free(event_info);
        cJSON_Delete(arg);
        return;
    }
    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }

    video_event_info->data = arg;

    event_info->evt_type = CAT_INT_EVT_VIDEO_TO_APP;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void*) video_event_info;
    cat_queue_post_event(event_info);
    ccl_console_log(CCL_LOG_LEVEL_INFO, "at:cat_report_video_events: --");
}

int cat_track_network_request(cat_network_request_info_t *nw_info) {
    
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_network_request ++");
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "cat_track_network_request: app tracker is paused");
        return CAT_ERROR;
    }
    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - tracker is not started");
        return CAT_ERROR;
    }
    if(nw_info == NULL){
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - nw info is null");
        return CAT_ERROR;
    }

    if(nw_info->target_url[0] == '\0') {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - invalid target_url(mandatory field)");
        return CAT_ERROR;
    }

    // check for feature enable and blocklist
    if(cat_util_check_network_req_blocked(nw_info->target_url)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_network_request: network request is not enabled in RC");
        return CAT_ERROR;
    }

    if(nw_info->method[0] == '\0') {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - invalid method(mandatory field)");
        return CAT_ERROR;
    }

    if(nw_info->request_timestamp == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - invalid request_timestamp(mandatory field)");
        return CAT_ERROR;
    }
    if(nw_info->response_timestamp == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - invalid response_timestamp(mandatory field)");
        return CAT_ERROR;
    }
    if(nw_info->response_code <= 0) {
        nw_info->response_code = 0;
    }

    // post the custom event.
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }
    cat_network_request_info_t *nw_req_event_info = (cat_network_request_info_t *) gPlatformIf->mem_alloc(sizeof(cat_network_request_info_t));
    if (!nw_req_event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_network_request - failed to create memory for cat_network_request_info_t");
        gPlatformIf->mem_free(event_info);
        return CAT_MEMORY_ERROR;
    }
    uint64_t cur_time = 0;
    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }

    // copy the event data
    strcpy(nw_req_event_info->target_url, nw_info->target_url);
    strcpy(nw_req_event_info->method, nw_info->method);
    nw_req_event_info->response_code = nw_info->response_code;
    nw_req_event_info->request_timestamp = nw_info->request_timestamp;
    nw_req_event_info->response_timestamp = nw_info->response_timestamp;

    event_info->evt_type = CAT_EXT_EVT_NW_REQ;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void*) nw_req_event_info;
    cat_queue_post_event(event_info);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_network_request --");
    return CAT_SUCCESS;
}

int cat_track_app_install(void) {

    uint64_t cur_time = 0;
    cat_event_info_t *event_info;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_app_install ++ ");

    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_app_install - tracker is not started");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_app_install: app tracker is paused");
        return CAT_ERROR;
    }

    if(!cat_util_get_feature_enable(CAT_FEATURE_APP_INSTALL)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_app_install: app install is not enabled in RC");
        return CAT_SUCCESS;
    }

    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
    // post internal event for app install
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_app_install - failed to create memory for event_info");
        return CAT_ERROR;
    }
    event_info->evt_type = CAT_EXT_EVT_APP_INSTALL;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = NULL;
    cat_queue_post_event(event_info);
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_app_install -- ");
    return CAT_SUCCESS;
}

int cat_set_application_info(cat_app_info_t *app_info) {
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_set_application_info ++");

    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_application_info - tracker is not started");
        return CAT_ERROR;
    }
    // if(gAppPaused) {
    //     ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_application_info: app tracker is paused");
    //     return;
    // }

    if (strlen(app_info->app_build) == 0 || strcmp(app_info->app_build, " ") == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_application_info: app_build is empty");
        return CAT_ERROR;
    }

    if (strlen(app_info->app_version) == 0 || strcmp(app_info->app_version, " ") == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_application_info: app_version is empty");
        return CAT_ERROR;
    }

    if (app_info->app_load_start > 0) {
        if (app_info->app_load_end > 0) {
            if (app_info->app_load_start > app_info->app_load_end) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_set_application_info: app_load_start is greater than app_load_end -ignoring");
                app_info->app_load_start = 0;
            }
        } else {
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_set_application_info: app_load_end is less than or equal to zero - ignoring");
            app_info->app_load_start = 0;
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_set_application_info: app_load_start is less than or equal to zero - ignoring");
        app_info->app_load_start = 0;
    }

    // set the application info
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    snprintf(gAppInfo.app_build, sizeof(gAppInfo.app_build), "%s", app_info->app_build);
    snprintf(gAppInfo.app_version, sizeof(gAppInfo.app_version), "%s", app_info->app_version);
    gAppInfo.app_load_start = app_info->app_load_start;
    gAppInfo.app_load_end = app_info->app_load_end;

    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_set_application_info --");
    return CAT_SUCCESS;
}

int cat_track_anr(cat_anr_info_t *anr_info) {

    uint64_t cur_time = 0;
    cat_event_info_t *event_info;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_anr ++ ");

    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_anr - tracker is not started");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_anr: app tracker is paused");
        return CAT_ERROR;
    }

    if(!cat_util_get_feature_enable(CAT_FEATURE_ANR)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_anr: anr is not enabled in RC");
        return CAT_SUCCESS;
    }

    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
    // post event for anr
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_anr - failed to create memory for event_info");
        return CAT_ERROR;
    }
    cat_anr_info_t *anr = (cat_anr_info_t *) gPlatformIf->mem_alloc(sizeof(cat_anr_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_anr - failed to create memory for anr event");
        gPlatformIf->mem_free(event_info);
        return CAT_ERROR;
    }
    memset(anr, 0,sizeof(cat_anr_info_t));
    anr->anr_start = anr_info->anr_start;
    if(anr_info->anr_reason != NULL) {
        anr->anr_reason = ccl_strdup(anr_info->anr_reason);
    }

    event_info->evt_type = CAT_EXT_EVT_ANR;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void *)anr;
    cat_queue_post_event(event_info);
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_anr -- ");
    return CAT_SUCCESS;
}

int cat_track_application_error(cat_app_error_info_t *error_info) {

    uint64_t cur_time = 0;
    cat_event_info_t *event_info;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_application_error ++ ");

    if(error_info == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error: error info is NULL");
        return CAT_ERROR;
    }
    if(error_info->error_lang == CAT_ERROR_LANG_UNKNOWN) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error: error language is unknown");
        return CAT_ERROR;
    }

    if(!cat_util_validate_and_truncate(error_info->error_msg, STR_MAX_LEN_2048)) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error: error message is NULL");
        return CAT_ERROR;
    }

    if (!cat_util_get_init_flag()) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error - tracker is not started");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error: app tracker is paused");
        return CAT_ERROR;
    }

    if(!cat_util_get_feature_enable(CAT_FEATURE_APP_ERROR)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_application_error: application error is not enabled in RC");
        return CAT_SUCCESS;
    }

    if (gPlatformIf->epoch_time_ms) {
        cur_time = gPlatformIf->epoch_time_ms();
    }
    // post event for application error
    event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error - failed to create memory for event_info");
        return CAT_ERROR;
    }
    cat_app_error_info_t *error = (cat_app_error_info_t *) gPlatformIf->mem_alloc(sizeof(cat_app_error_info_t));
    if (!error) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_track_application_error - failed to create memory for error event");
        gPlatformIf->mem_free(event_info);
        return CAT_ERROR;
    }
    memset(error, 0,sizeof(cat_app_error_info_t));
    error->error_msg = ccl_strdup(error_info->error_msg);

    error->error_lang = error_info->error_lang;
    error->is_fatal = error_info->is_fatal;
    error->thread_id = error_info->thread_id;
    error->line_column = error_info->line_column;
    error->line_number = error_info->line_number;

    if(cat_util_validate_and_truncate(error_info->thread_name, STR_MAX_LEN_1024)) {
        error->thread_name = ccl_strdup(error_info->thread_name);
    }
    if(cat_util_validate_and_truncate(error_info->stack_trace, STR_MAX_LEN_8192)) {
        error->stack_trace = ccl_strdup(error_info->stack_trace);
    }
    if(cat_util_validate_and_truncate(error_info->cause_stack_trace, STR_MAX_LEN_8192)) {
        error->cause_stack_trace = ccl_strdup(error_info->cause_stack_trace);
    }
    if(cat_util_validate_and_truncate(error_info->class_name, STR_MAX_LEN_1024)) {
        error->class_name = ccl_strdup(error_info->class_name);
    }
    if(cat_util_validate_and_truncate(error_info->exception_name, STR_MAX_LEN_1024)) {
        error->exception_name = ccl_strdup(error_info->exception_name);
    }
    if(cat_util_validate_and_truncate(error_info->file_name, STR_MAX_LEN_1024)) {
        error->file_name = ccl_strdup(error_info->file_name);
    }

    event_info->evt_type = CAT_EXT_EVT_APP_ERROR;
    event_info->evt_occur_time = cur_time;
    event_info->evt_data = (void *)error;
    cat_queue_post_event(event_info);
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "at: cat_track_application_error -- ");
    return CAT_SUCCESS;
}

/// This function is used to set the custom tags, key-value pairs
int cat_set_custom_tags(ccl_dictionary_t *tags)
{
    cJSON *json = NULL;

    if (!cat_util_get_init_flag()) {
        fprintf(stderr, "ERROR: at:cat_set_custom_tags: tracker is not started \n");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_custom_tags: app tracker is paused");
        return CAT_ERROR;
    }

    if(tags && ccl_dictionary_size(tags) > 0) {
        json = cat_util_dictionary_to_json(tags);
        char *jsonStr = cJSON_PrintUnformatted(json);
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at:cat_set_custom_tags: cJSON tags:%s",jsonStr);
        gPlatformIf->mem_free(jsonStr);
    }
    else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_custom_tags: invalid tags");
        return CAT_ERROR;
    }

    // handle the custom tag set
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_set_custom_tags - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }

    event_info->evt_type = CAT_EXT_SET_TAG;
    event_info->evt_data = (void*) json;
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;
}

/// This function is used to set the custom tags, key-value pairs
int cat_clear_custom_tags(char *keys[], int key_count)
{

    if (!cat_util_get_init_flag()) {
        fprintf(stderr, "ERROR: at:cat_unset_custom_tags: tracker is not started \n");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_unset_custom_tags: app tracker is paused");
        return CAT_ERROR;
    }

    if(keys == NULL || key_count == 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_unset_custom_tags: no keys or key count");
        return CAT_ERROR;
    }

    // handle the custom tag set
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_unset_custom_tags - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }

    char **new_keys = (char **)gPlatformIf->mem_alloc(sizeof(char *) * key_count);
    if (!new_keys) {
        perror("Failed to allocate memory for key pointers");
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_unset_custom_tags - failed to create memory for keys");
        gPlatformIf->mem_free(event_info);
        return CAT_MEMORY_ERROR;
    }
    for(int i=0; i< key_count; i++) {
        if(keys[i] != NULL) {
            new_keys[i] = ccl_strdup(keys[i]);
        }
    }

    event_info->evt_type = CAT_EXT_UNSET_TAG;
    event_info->evt_data = (void*) new_keys;
    event_info->evt_occur_time = key_count; // using the evt_occur time to pass this info.
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;
}

/// This function is used to clear all the custom tags
int cat_clear_all_custom_tags()
{
    if (!cat_util_get_init_flag()) {
        fprintf(stderr, "ERROR: at:cat_clear_all_custom_tags: tracker is not started \n");
        return CAT_ERROR;
    }
    if(gAppPaused) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_clear_all_custom_tags: app tracker is paused");
        return CAT_ERROR;
    }

    // handle the custom tag set
    cat_event_info_t *event_info = (cat_event_info_t *) gPlatformIf->mem_alloc(sizeof(cat_event_info_t));
    if (!event_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_clear_all_custom_tags - failed to create memory for event_info");
        return CAT_MEMORY_ERROR;
    }
    event_info->evt_type = CAT_EXT_CLEAR_TAG;
    cat_queue_post_event(event_info);

    return CAT_SUCCESS;
}