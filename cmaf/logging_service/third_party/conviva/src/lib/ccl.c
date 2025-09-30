#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "session.h"
#include "dictionary.h"
#include "protocol.h"

extern ccl_platform_t *gPlatformIf;

extern ccl_session_t *mGlobalSession;

static ccl_platform_t mPlatformIf;

static int mHasInitialized = 0;

static void *mLock = NULL;

ccl_platform_t *gPlatformIf = &mPlatformIf;

ccl_session_t *mGlobalSession = NULL;

extern void notifier_network_connection_type(ccl_notifier_context_t *ctx, const char *type);
extern void notifier_network_signal_strength(ccl_notifier_context_t *ctx, double value);
extern void notifier_wifi_ssid(ccl_notifier_context_t *ctx, const char *ssid);
extern void notifier_wifi_link_encryption(ccl_notifier_context_t *ctx, const char *link_encryption);

void* ccl_mem_alloc (size_t mem_size);
void ccl_mem_free (void *memory);

/**
 * cclInit
 */
int ccl_init(const char *customer_key,
             const ccl_platform_t *platform_interface,
             const ccl_settings_t *settings)
{
    if (mHasInitialized) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_init: already initialized");
        return CCL_ERROR;
    }

    if (!customer_key || strlen(customer_key) > CCL_MAX_CUSTOMER_ID_LENGTH) {

        fprintf(stderr, "ccl_init: customer_key not found or invalid\n");
        return CCL_ERROR;
    }

    if (!platform_interface) {
        fprintf(stderr, "ccl_init: platform_interface not found\n");
        return CCL_ERROR;
    }

    if (!platform_interface->save_data ||
        !platform_interface->load_data ||
        !platform_interface->http_post_request ||
        !platform_interface->console_log ||
        !platform_interface->epoch_time_ms ||
        !platform_interface->get_platform_metadata ||
        !platform_interface->create_timer ||
        !platform_interface->destroy_timer ||
        !platform_interface->rand ||
        !platform_interface->mutex_init ||
        !platform_interface->mutex_lock ||
        !platform_interface->mutex_unlock ||
        !platform_interface->mutex_destroy ||
        !platform_interface->rwlock_init ||
        !platform_interface->rwlock_rdlock ||
        !platform_interface->rwlock_wrlock ||
        !platform_interface->rwlock_unlock ||
        !platform_interface->rwlock_destroy) {
        fprintf(stderr, "ccl_init: all platform_interface methods must be implemented\n");
        return CCL_ERROR;
    }

    gPlatformIf->save_data = platform_interface->save_data;
    gPlatformIf->load_data = platform_interface->load_data;
    gPlatformIf->http_post_request = platform_interface->http_post_request;
    gPlatformIf->console_log = platform_interface->console_log;
    gPlatformIf->epoch_time_ms = platform_interface->epoch_time_ms;
    gPlatformIf->get_platform_metadata = platform_interface->get_platform_metadata;
    gPlatformIf->create_timer = platform_interface->create_timer;
    gPlatformIf->destroy_timer = platform_interface->destroy_timer;
    gPlatformIf->rand = platform_interface->rand;
    gPlatformIf->mutex_init = platform_interface->mutex_init;
    gPlatformIf->mutex_lock = platform_interface->mutex_lock;
    gPlatformIf->mutex_unlock = platform_interface->mutex_unlock;
    gPlatformIf->mutex_destroy = platform_interface->mutex_destroy;
    gPlatformIf->rwlock_init = platform_interface->rwlock_init;
    gPlatformIf->rwlock_rdlock = platform_interface->rwlock_rdlock;
    gPlatformIf->rwlock_wrlock = platform_interface->rwlock_wrlock;
    gPlatformIf->rwlock_unlock = platform_interface->rwlock_unlock;
    gPlatformIf->rwlock_destroy = platform_interface->rwlock_destroy;

    if (NULL != platform_interface->mem_alloc && NULL != platform_interface->mem_free) {
        gPlatformIf->mem_alloc = platform_interface->mem_alloc;
        gPlatformIf->mem_free = platform_interface->mem_free;
    } else {
        gPlatformIf->mem_alloc = ccl_mem_alloc;
        gPlatformIf->mem_free  = ccl_mem_free;
    }

    if (gPlatformIf->mutex_init) {
        mLock = gPlatformIf->mutex_init();
        if (!mLock) {
            fprintf(stderr, "mutex_init returns null\n");
        }
    }

    if (mLock) {
        gPlatformIf->mutex_lock(mLock);
    }

    pGlobalMetadata->network_signal_strength = DEFAULT_SIGNAL_STRENGTH;

    mHasInitialized = 1;

    if (ccl_settings_init(customer_key, settings)) {
        goto error;
    }

    ccl_session_init();

    ccl_queue_init();

    if (gPlatformIf->get_platform_metadata) {
        gPlatformIf->get_platform_metadata(gProtocol->platform_metadata);
    }

    if (mLock) {
        gPlatformIf->mutex_unlock(mLock);
    }

    return CCL_SUCCESS;

 error:
    if (mLock) {
        gPlatformIf->mutex_unlock(mLock);
    }

    ccl_cleanup();

    return CCL_ERROR;
}

/**
 * Cleanup all sessions.
 */
void ccl_cleanup(void)
{
    int session_size;
    ccl_session_t **session;

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_cleanup: ccl_init has not been called or failed\n");
        return;
    }

    if (mLock) {
        gPlatformIf->mutex_lock(mLock);
    }

    session = ccl_session_get_sessions(&session_size);

    if (session && session_size > 0) {
        int i;
        for (i = 0; i < session_size; i++) {
            ccl_session_destroy(session[i]);
	    session[i] = NULL;
        }
        gPlatformIf->mem_free(session);
    }

    ccl_settings_cleanup();

    ccl_queue_done();

    ccl_session_done();

    memset(gProtocol->platform_metadata, 0, sizeof(ccl_platform_metadata_t));

    mGlobalSession = NULL;

    gPlatformIf->mem_free(pGlobalMetadata->network_connection_type);
    pGlobalMetadata->network_connection_type = NULL;
    gPlatformIf->mem_free(pGlobalMetadata->wifi_ssid);
    pGlobalMetadata->wifi_ssid = NULL;
    gPlatformIf->mem_free(pGlobalMetadata->wifi_link_encryption);
    pGlobalMetadata->wifi_link_encryption = NULL;

    mHasInitialized = 0;

    if (mLock) {
        gPlatformIf->mutex_unlock(mLock);
        gPlatformIf->mutex_destroy(mLock);
        mLock = NULL;
    }
}

/**
 * Create a monitoring session.
 */
ccl_session_t *ccl_session_create(ccl_content_info_t *content_info)
{
    ccl_session_t *session;
    ccl_session_info_t sInfo;

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_create: ccl_init has not been called or failed\n");
        return NULL;
    }

    if (!content_info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_create: null content_info");
        return NULL;
    }

    //Session Information
    sInfo.session_type = CCL_SESSION_VIDEO;
    sInfo.associate_session_id = -1;
    session = ccl_session_allocate(&sInfo, content_info);
    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_create: failed to create a session");
        return NULL;
    }

    ccl_session_start(session);

    return session;
}

ccl_session_t *ccl_ad_session_create(ccl_session_t *content_session, ccl_content_info_t *ad_content_info)
{
    ccl_session_t *session;
    ccl_session_info_t sInfo;

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_ad_create: ccl_init has not been called or failed\n");
        return NULL;
    }

    if (content_session == NULL || ad_content_info == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_ad_create: failed to create a session");
        return NULL;
    }

    if (content_session->session_type != CCL_SESSION_VIDEO) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_ad_create: Invalid content session");
        return NULL;
    }

    //Session Information
    sInfo.session_type = CCL_SESSION_AD;
    sInfo.associate_session_id = content_session->session_id;

    session = ccl_session_allocate(&sInfo, ad_content_info);
    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_ad_create: failed to create a session");
        return NULL;
    }

    ccl_session_start(session);

    return session;
}


/**
 * Destroy session. Should be called when a video session is over.
 */
int ccl_session_destroy(ccl_session_t *session)
{
    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_destroy: ccl_init has not been called or failed\n");
        return CCL_ERROR;
    }

    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_destroy: null session");
        return CCL_ERROR;
    }

    ccl_session_stop(session);

    ccl_session_free(session);
    session = NULL;

    return CCL_SUCCESS;
}

/**
 * Attach streamer to session identified by the session id.
 */
int ccl_session_player_attach(ccl_session_t *session, const ccl_player_t *player, void *player_data)
{
    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_player_attach: ccl_init has not been called or failed\n");
        return CCL_ERROR;
    }

    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_player_attach: null session");
        return CCL_ERROR;
    }

    return ccl_session_attach_streamer(session, player, player_data);
}

/**
 * Detach streamer from a session identified by the session id.
 */
int ccl_session_player_detach(ccl_session_t *session)
{
    if (!mHasInitialized) {
        fprintf(stderr, "ccl_session_player_detach: ccl_init has not been called or failed\n");
        return CCL_ERROR;
    }

    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_player_detach: null session");
        return CCL_ERROR;
    }

    return ccl_session_detach_streamer(session);
}


/// This function is used to send Conviva Player Insights Event, not
/// associated with a video session. Events have a name and a list of
/// key value pairs as event attributes.
int ccl_send_event(const char *name, ccl_dictionary_t *attributes)
{
    ccl_dictionary_t *d = NULL;
    ccl_session_info_t sInfo;

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_send_event: ccl_init has not been called or failed\n");
        return CCL_ERROR;
    }

    if (!name) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_send_event: null event name");
        return CCL_ERROR;
    }

    if (!mGlobalSession) {
        sInfo.session_type = CCL_SESSION_GLOBAL;
        mGlobalSession = ccl_session_allocate(&sInfo, NULL);
        ccl_session_start(mGlobalSession);
    }

    if (attributes) {
        int size = 0;
        ccl_entry_t **list = ccl_dictionary_entries(attributes, &size);
        if (size > 0) {
            int i;
            d = ccl_dictionary_create();
            for (i = 0; i < size; i++) {
                ccl_dictionary_tput(d, list[i]->key, list[i]->value, list[i]->type);
            }
        }
        gPlatformIf->mem_free(list);
    }

    return ccl_session_send_event_internal(mGlobalSession, name, d);
}


/// This function is used to send Conviva Player Insights Event
/// associated with a video session. Events have a name and a list of
/// key value pairs as event attributes.
int ccl_session_send_event(ccl_session_t *session, const char *name, ccl_dictionary_t *attributes)
{
    ccl_dictionary_t *d = NULL;

    if (!mHasInitialized) {
        fprintf(stderr, "ccl_send_event_ext: ccl_init has not been called or failed\n");
        return CCL_ERROR;
    }

    if (!name) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_send_event_ext: null event name");
        return CCL_ERROR;
    }

    if (!session) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_session_event_ext: null session");
        return CCL_ERROR;
    }

    if (attributes) {
        int size = 0;
        ccl_entry_t **list = ccl_dictionary_entries(attributes, &size);
        if (size > 0) {
            int i;
            d = ccl_dictionary_create();
            for (i = 0; i < size; i++) {
                ccl_dictionary_tput(d, list[i]->key, list[i]->value, list[i]->type);
            }
        }
        gPlatformIf->mem_free(list);
    }

    return ccl_session_send_event_internal(session, name, d);
}

/**
 * Create a new ccl_content_info with specified assetName and tags.
 */
ccl_content_info_t *ccl_content_info_create(void)
{
    ccl_content_info_t *info = (ccl_content_info_t *) gPlatformIf->mem_alloc(sizeof(ccl_content_info_t));

    if (!info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_content_info_create: not enough memory");
        return NULL;
    }

    memset(info, 0, sizeof(ccl_content_info_t));

    //Set Default Value.
    info->is_live = -1;
    info->duration = -1;
    info->default_bitrate = -1;
    //info->encoded_fps = -1;

    return info;
}

/**
 * Destroy specified ccl_content_info.
 */
void ccl_content_info_destroy(ccl_content_info_t * info)
{
    if (!info) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_content_info_destroy: contentInfo not found");
        return;
    }

    gPlatformIf->mem_free(info);
}

void ccl_settings_create (ccl_settings_t *settings)
{
    if (!settings) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_settings_create: NULL pointer received");
        return;
    }

    snprintf(settings->gateway_url, sizeof(settings->gateway_url),"%s", CCL_DEFAULT_SCU_GATEWAY_URL);
    settings->heartbeat_interval = CCL_DEFAULT_HEARTBEAT_INTERVAL;
    settings->player_poll_interval = CCL_DEFAULT_PLAYER_POLL_INTERVAL;
    settings->log_level = CCL_DEFAULT_LOG_LEVEL;
    settings->enable_player_state_inference = 0;

    return;
}

void ccl_settings_destroy (ccl_settings_t * settings)
{
    if (!settings) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_settings_destroy: settings not found");
        return;
    }
}

void ccl_notify_network_connection_type(const char *type)
{
    if (!mHasInitialized) return;

    const char *n = type ? ((strlen(type) > 0) ? type : NULL) : NULL;
    const char *o = pGlobalMetadata->network_connection_type ?
      ((strlen(pGlobalMetadata->network_connection_type) > 0) ?
       pGlobalMetadata->network_connection_type : NULL) : NULL;

    if ((n == o) || // both null
        (!n && !o && !strcmp(n, o))) { // same string
        return;
    }

    int i;
    int length;
    ccl_session_t **list;
    list = ccl_session_get_sessions(&length);
    for (i = 0; i < length; i++) {
        ccl_session_network_connection_type_change_event(list[i], n, o);
    }
    gPlatformIf->mem_free(list);

    if (pGlobalMetadata->network_connection_type) {
        gPlatformIf->mem_free(pGlobalMetadata->network_connection_type);
        pGlobalMetadata->network_connection_type = NULL;
    }
    if (n) {
        pGlobalMetadata->network_connection_type = ccl_strdup(n);
    }
}

void ccl_notify_network_signal_strength(double value)
{
    if (!mHasInitialized) return;

    double diff = value - pGlobalMetadata->network_signal_strength;
    diff = diff > 0 ? diff : -diff;
    if (diff > 1.0e-3) {
        pGlobalMetadata->network_signal_strength = value;
    }
}

/***
*  Removed feature of supporting ssid.
*
*void ccl_notify_network_wifi_ssid(const char *ssid)
*{
*    if (!mHasInitialized) return;
*
*    const char *n = ssid ? ((strlen(ssid) > 0) ? ssid : NULL) : NULL;
*    const char *o = pGlobalMetadata->wifi_ssid ?
*      ((strlen(pGlobalMetadata->wifi_ssid) > 0) ?
*       pGlobalMetadata->wifi_ssid : NULL) : NULL;
*
*    if ((n == o) || // both null
*        (!n && !o && !strcmp(n, o))) { // same string
*        return;
*    }
*
*    int i;
*    int length;
*    ccl_session_t **list;
*    list = ccl_session_get_sessions(&length);
*    for (i = 0; i < length; i++) {
*        ccl_session_wifi_ssid_change_event(list[i], n, o);
*    }
*    gPlatformIf->mem_free(list);
*
*    if (pGlobalMetadata->wifi_ssid) {
*        gPlatformIf->mem_free(pGlobalMetadata->wifi_ssid);
*        pGlobalMetadata->wifi_ssid = NULL;
*    }
*    if (n) {
*        pGlobalMetadata->wifi_ssid = ccl_strdup(n);
*    }
*}
*
*/

void ccl_notify_network_wifi_link_encryption(const char *le)
{
    if (!mHasInitialized) return;

    const char *n = le ? ((strlen(le) > 0) ? le : NULL) : NULL;
    const char *o = pGlobalMetadata->wifi_link_encryption ?
      ((strlen(pGlobalMetadata->wifi_link_encryption) > 0) ?
       pGlobalMetadata->wifi_link_encryption : NULL) : NULL;

    if ((n == o) || // both null
        (!n && !o && !strcmp(n, o))) { // same string
        return;
    }

    int i;
    int length;
    ccl_session_t **list;
    list = ccl_session_get_sessions(&length);
    for (i = 0; i < length; i++) {
        ccl_session_wifi_link_encryption_change_event(list[i], n, o);
    }
    gPlatformIf->mem_free(list);

    if (pGlobalMetadata->wifi_link_encryption) {
        gPlatformIf->mem_free(pGlobalMetadata->wifi_link_encryption);
        pGlobalMetadata->wifi_link_encryption = NULL;
    }

    if (n) {
        pGlobalMetadata->wifi_link_encryption = ccl_strdup(n);
    }
}

unsigned int ccl_session_get_session_id(ccl_session_t *session)
{
    if(!session)
    {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_content_info_destroy: contentInfo not found");
        return 0;
    }

    return session->session_id;
}

char* ccl_get_client_id(void)
{
    return gClientId;
}

void* ccl_mem_alloc (size_t mem_size)
{
    if(mem_size > 0)
        return malloc(mem_size);

    return NULL;
}

void ccl_mem_free (void *memory)
{
    if(NULL != memory)
        free(memory);
}
