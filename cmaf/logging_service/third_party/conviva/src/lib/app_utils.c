#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <ctype.h>

#include "settings.h"
#include "app_utils.h"
#include "dictionary.h"
#include "remote_config.h"
#include "app_constants.h"

extern ccl_platform_t *gPlatformIf;

int gCatInitialized = 0;

/* mutex for eco enable */
extern void *gCatFeatureLock;
/* mutex for remote config */
extern void *gCatRcLock;

/* remote config fetch progress */
static int rc_fetch_in_progress = 0;

char *gAppGwUrl = NULL;

int cat_util_get_rc_fetch_status() {
    return rc_fetch_in_progress;
}

void cat_util_set_rc_fetch_status(int status) {
    rc_fetch_in_progress = status;
}

char* cat_util_generate_clid(void) {

    int index;
    char *client_id;

    if ((client_id = (char *) gPlatformIf->mem_alloc(
		CCL_MAX_CLIENT_ID_LENGTH)) == NULL) {
        return NULL;
    }
    memset(client_id, 0,CCL_MAX_CLIENT_ID_LENGTH);
    for(index = 0; index < 4;index++){
        if(strlen(client_id) != 0){
            strcpy(client_id + strlen(client_id),".");
        }
        unsigned int rand_val = (unsigned int) gPlatformIf->rand();
        sprintf(client_id+strlen(client_id),"%u",rand_val);
    }
    return client_id;
}

void cat_util_remove_escape_chars(char *str) {
    int src = 0, dst = 0;

    while (str[src] != '\0') {
        if (str[src] == '\\') {
            // If a backslash is found, skip it and move to the next character
            src++;
        }
        // Copy the next character to the destination position
        str[dst] = str[src];
        src++;
        dst++;
    }
    // Null-terminate the string
    str[dst] = '\0';
}

void cat_util_set_init_flag(int value) {

    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_lock(gCatFeatureLock);
    }

    gCatInitialized = value;

    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_unlock(gCatFeatureLock);
    }
}

int cat_util_get_init_flag(void) {

    int value = 0;
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_lock(gCatFeatureLock);
    }
    value = gCatInitialized;
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_unlock(gCatFeatureLock);
    }
    return value;
}

void cat_util_format_string(char *str) {
    int i, j = 0;
    int length = strlen(str);
    int inside_quotes = 0;

    // Iterate through the string
    for (i = 0; i < length; i++) {
        // Check for quotes and toggle inside_quotes flag
        if (str[i] == '"') {
            inside_quotes = !inside_quotes;
            str[j++] = str[i];  // Copy the quote itself
        }
        // If inside quotes, copy spaces
        else if (inside_quotes) {
            if (str[i] != '\t' && str[i] != '\n') {
                str[j++] = str[i];  // Copy everything except tabs/newlines
            }
        }
        // If outside quotes, remove spaces, tabs, and newlines
        else {
            if (str[i] != '\t' && str[i] != '\n' && str[i] != ' ') {
                str[j++] = str[i];
            }
        }
    }
    // Null terminate the new string
    str[j] = '\0';
}

char* cat_util_get_rc_as_str() {
    char *rc_str = NULL;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gJsonRemoteConfig) {
        rc_str = ccl_strdup(gJsonRemoteConfig);
    } else {
        // This scenario should not come, if log is coming, check the remote config default value
        ccl_console_log(CCL_LOG_LEVEL_INFO, "au: cat_util_get_rc_as_str - remote config is NULL");
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return rc_str;
}

// Helper function to perform case-insensitive character comparison
int cat_util_strncasecmp(const char *s1, char *s2, size_t n) {
    while (n && *s1 && *s2) {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return (unsigned char)tolower(*s1) - (unsigned char)tolower(*s2);
        }
        s1++;
        s2++;
        n--;
    }
    return n == 0 ? 0 :(unsigned char)*s1 - (unsigned char)*s2;
}

// Case-insensitive strstr function
char* cat_util_strncasestr(const char *str1, char *str2) {
    size_t len = strlen(str2);

    if (len == 0) {
        return (char *)str1;  // If needle is empty, return the haystack.
    }

    while (*str1) {
        if (cat_util_strncasecmp(str1, str2, len) == 0) {
            return (char *)str1;  // Found case-insensitive match.
        }
        str1++;
    }
    return NULL;  // No match found.
}

// Release the memory 
void cat_util_rc_release_memory(cat_remote_config_t *rc) {

    if(rc == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_rc_release_memory - ");
        return; 
    }
    // release the network config memory
    if(rc->nw_config.encoding) {
        gPlatformIf->mem_free(rc->nw_config.encoding);
    }
    if(rc->nw_config.endpoint) {
        gPlatformIf->mem_free(rc->nw_config.endpoint);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_rc_release_memory - released nw_config ");

    // release custom event config memory
    if(rc->ce_config.blocklist_size > 0 && rc->ce_config.blocklist){
        int count = 0;
        while(count < rc->ce_config.blocklist_size) {
            if(rc->ce_config.blocklist[count]) {
                gPlatformIf->mem_free(rc->ce_config.blocklist[count]);
            }
            count++;
        }
        gPlatformIf->mem_free(rc->ce_config.blocklist);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_rc_release_memory - released ce_config ");

    // release network request tracking config memory
    if(rc->nw_req_config.blocklist_size > 0 && rc->nw_req_config.blocklist){
        int count = 0;
        while(count < rc->nw_req_config.blocklist_size) {
            if(rc->nw_req_config.blocklist[count]) {
                gPlatformIf->mem_free(rc->nw_req_config.blocklist[count]);
            }
            count++;
        }
        gPlatformIf->mem_free(rc->nw_req_config.blocklist);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_rc_release_memory - released nw_req_config ");
}

// Memory is assigned by the caller and donot free in the caller
void cat_util_set_rc(char *new_conf) {

    cat_remote_config_t *curr_conf = cat_util_get_default_config();

    ccl_dictionary_t *rc = ccl_dictionary_from_json(new_conf);
    if(!rc) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - failed to convert json to dictionary");
        return;
    }
    // parse the remote config
    int ret = cat_parse_remote_config(rc, curr_conf);
    ccl_dictionary_destroy(rc);

    if(curr_conf == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - curr_conf is NULL from cat_parse_remote_config");
        return;
    }

    if(ret == CAT_SUCCESS) {
    
        if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
            gPlatformIf->mutex_lock(gCatRcLock);
        }
        // Update the remote config to persistent 
        if(gJsonRemoteConfig) {
            // Free the memory of existing remote config and assign new values.
            gPlatformIf->mem_free(gJsonRemoteConfig);
            gJsonRemoteConfig = ccl_strdup(new_conf);
        } else {
            gJsonRemoteConfig = ccl_strdup(new_conf);
        }
        // Update the remote config to global structure
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - before release :%p",gRemoteConfig);

        cat_util_rc_release_memory(gRemoteConfig);
        if(gRemoteConfig){
            gPlatformIf->mem_free(gRemoteConfig);
            gRemoteConfig = NULL;
        }
        gRemoteConfig = curr_conf;
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - after curr_conf updated to gRemoteConfig :%d",gRemoteConfig->rc_version);
        if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
            gPlatformIf->mutex_unlock(gCatRcLock);
        }
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - storing remote config :%s",gJsonRemoteConfig);
        ccl_save_data();
        // configure the app gw url
        cat_util_configure_app_gw_url();

    } else {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_rc - cat_parse_remote_config return failure");
        // TODO check if we need to update anything else here.
        return;
    }
    
}

int cat_util_get_rc_ver() {
    int version = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        version = gRemoteConfig->rc_version;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }

    return version;
}

uint64_t cat_util_get_rc_cri() {
    uint64_t cri = CAT_DEFAULT_RC_FETCH_DELAY_IN_M;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        cri = gRemoteConfig->cri;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }

    return (cri*60*1000);
}

int cat_util_get_phb_interval() {
    int interval = CAT_DEFAULT_PHB_INTERVAL_S;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        interval = gRemoteConfig->tracker_config.periodic_heartbeat_interval;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return (interval*1000);
}
int cat_util_get_phb_enable() {
    int enable = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        enable = gRemoteConfig->tracker_config.enable_periodic_heartbeat;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return enable;
}
int cat_util_get_phb_delay() {
    int delay = CAT_DEFAULT_PHB_DELAY_S;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        delay = gRemoteConfig->tracker_config.periodic_heartbeat_delay;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return (delay*1000);
}
int cat_util_get_screen_view_enable() {
    int enable = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        enable = gRemoteConfig->tracker_config.screen_view_enable;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return enable;
}

int cat_util_check_network_req_blocked(char *name) {
    int blocked = 1;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        // check feature enable
        if(gRemoteConfig->nw_req_config.enable == 1) {
            if(gRemoteConfig->nw_req_config.blocklist_size > 0 && gRemoteConfig->nw_req_config.blocklist){
                int count = 0;
                while(count < gRemoteConfig->nw_req_config.blocklist_size) {
                    // checking against all urls blocked
                    if(strcmp(gRemoteConfig->nw_req_config.blocklist[count],"") == 0) {
                        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_check_network_req_enable - "" found in the blocklist - ignoring");
                        count++;
                        continue;
                    }
                    if(strcmp(gRemoteConfig->nw_req_config.blocklist[count],"*") == 0) {
                        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_check_network_req_enable - * found in the blocklist");
                        blocked = 1;
                        break;
                    }
                    // check for the key contains
                    if(cat_util_strncasestr(name, gRemoteConfig->nw_req_config.blocklist[count]) != NULL) {
                        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_check_network_req_enable %s found in the blocklist",gRemoteConfig->nw_req_config.blocklist[count]);
                        blocked = 1;
                        break;
                    }
                    count++;
                }
                if(count == gRemoteConfig->nw_req_config.blocklist_size) {
                    blocked = 0;
                }
            }
            else {
                // No block list
                blocked = 0;
            }
        } else {
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_check_network_req_enable - feature not enabled in RC");
            blocked = 1;
        }
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return blocked;
}

int cat_util_get_mend() {
    int mend = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        mend = gRemoteConfig->nw_config.merge_endpoint;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return mend;
}
char* cat_util_get_endpoint_url() {
    char* url = NULL;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        url = ccl_strdup(gRemoteConfig->nw_config.endpoint);
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return url;
}

int cat_util_get_screen_context_enable() {
    int enable = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        enable = gRemoteConfig->tracker_config.screen_context;
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return enable;
}

int cat_util_is_event_blocked(const char *name) {
    int blocked = 0;
    if (name == NULL) return blocked;
    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig && gRemoteConfig->ce_config.blocklist_size > 0 && gRemoteConfig->ce_config.blocklist){
        int count = 0;
        while(count < gRemoteConfig->ce_config.blocklist_size) {
            // ignore the "" if there
            if(strcmp(gRemoteConfig->ce_config.blocklist[count],"") == 0) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_is_event_blocked - "" found in the blocklist - ignoring");
                count++;
                continue;
            }
            // checking against all urls blocked
            if(strcmp(gRemoteConfig->ce_config.blocklist[count],"*") == 0) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_is_event_blocked - * found in the blocklist");
                blocked = 1;
                break;
            }
            // check for the key contains
            if(cat_util_strncasestr(name, gRemoteConfig->ce_config.blocklist[count]) != NULL) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_is_event_blocked entry:%s found in the blocklist against event_name:%s",gRemoteConfig->ce_config.blocklist[count], name);
                blocked = 1;
                break;
            }
            count++;
        }
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return blocked;
}

uint64_t cat_util_get_last_rc_update_time() {

    uint64_t last_rc_update = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    last_rc_update = gRcLastEpoch;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_get_last_rc_update_time - gRcLastEpoch:%" PRIu64 ,last_rc_update);

    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }

    return last_rc_update;
}

void cat_util_set_last_rc_update_time(uint64_t epoch) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "au: cat_util_set_last_rc_update_time - epoch:%" PRIu64,epoch);
    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    gRcLastEpoch = epoch;
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
}
void cat_util_set_app_gw_url(char* url) {

    if(!url) {
        return;
    }
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_lock(gCatFeatureLock);
    }

    if(gAppGwUrl) gPlatformIf->mem_free(gAppGwUrl);
    gAppGwUrl = ccl_strdup(url);

    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_unlock(gCatFeatureLock);
    }
}
char* cat_util_get_app_gw_url() {

    char *url = NULL;
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_lock(gCatFeatureLock);
    }
    url = ccl_strdup(gAppGwUrl);
    if(gCatFeatureLock && gPlatformIf->mutex_lock != NULL){
        gPlatformIf->mutex_unlock(gCatFeatureLock);
    }
    return url;
}

int cat_util_get_encoding() {
    int enable = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        if(strcasecmp(gRemoteConfig->nw_config.encoding, "gzip") == 0) {
            enable = 1;
        }
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return enable;
}

void cat_util_configure_app_gw_url() {

    char ck[64] = {0};
    char gw_url[512];
    char *endpoint = cat_util_get_endpoint_url();;
    int mend = cat_util_get_mend();

    strcpy(ck, gCustomerKey);

    if (mend) {
        strcat(ck, ".");
        if (endpoint && strlen(endpoint) > 0) {
            if (strstr(endpoint, "https://") != NULL) {
                snprintf(gw_url, sizeof(gw_url), "%s%s%s", "https://", ck, endpoint + strlen("https://"));
            } else if (strstr(endpoint, "http://") != NULL) {
                snprintf(gw_url, sizeof(gw_url), "%s%s%s", "http://", ck, endpoint + strlen("http://"));
            } else {
                snprintf(gw_url, sizeof(gw_url), "https://%s%s", ck, endpoint);
            }
            strcat(gw_url, CAT_APP_GATEWAY_REQ);
        } else {
            snprintf(gw_url, sizeof(gw_url), "https://%s%s%s", ck, CAT_DEFAULT_APP_GW_WITHOUT_BASE, CAT_APP_GATEWAY_REQ);
        }
    } else {
        if (endpoint && strlen(endpoint) > 0 && strcmp(endpoint, " ") != 0) {
            snprintf(gw_url, sizeof(gw_url), "%s%s", endpoint, CAT_APP_GATEWAY_REQ);
        } else {
            snprintf(gw_url, sizeof(gw_url), "%s%s", CAT_DEFAULT_APP_GATEWAY_URL, CAT_APP_GATEWAY_REQ);
        }
    }
    if(endpoint) gPlatformIf->mem_free(endpoint);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"at:: cat_util_configure_app_gw_url new url: %s", gw_url);
    cat_util_set_app_gw_url(gw_url);

}

// void cat_util_get_default_network_block_list() {

// Default network blocklist
//     char *def_blocklist[63] = {
//     "pings.conviva.com",
//     "/wsg",
//     "/ctp",
//     //"conviva.com",
//     ".m3u8",
//     ".mpd",
//     ".ism",
//     ".m4",
//     ".mp4",
//     ".ts",
//     ".jpeg",
//     ".jpg",
//     ".png",
//     ".bmp",
//     "google-analytics.com",
//     "googlesyndication.com",
//     "googleapis",
//     "stats.g.doubleclick",
//     "chartbeat.com",
//     "omtrdc.net",
//     "app-measurement.com",
//     "firebase",
//     "newrelic",
//     "bitmovin.com/impression",
//     "bitmovin.com/analytics",
//     "api.segment.io",
//     "youbora",
//     "hotjar",
//     "mixpanel.com",
//     "nr-data.net",
//     "clevertap",
//     "auryc",
//     ".aac",
//     ".vtt",
//     ".googlevideo",
//     "webp",
//     "appsflyer",
//     "facebook",
//     "dynatrace",
//     "mparticle",
//     "npaw",
//     "doubleclick",
//     ".pdf",
//     "bookkeeper",
//     "kochava",
//     "mp3",
//     "marketingcloudapis",
//     "demdex",
//     "scorecardresearch",
//     "lura.live",
//     "perimeterx.net",
//     "permutive.app",
//     "segment.com",
//     "vaicore.site",
//     "boomtrain",
//     "ketchcdn",
//     "qualtrics",
//     ".svg",
//     "amplitude",
//     "datadoghq",
//     "branch.io",
//     "hotjar",
//     "splunkcloud",
//     "heap.io",
//     };

//     return &def_blocklist;
// }

cat_remote_config_t* cat_util_get_default_config() {

    cat_remote_config_t *default_rc = (cat_remote_config_t*) gPlatformIf->mem_alloc(sizeof(cat_remote_config_t));
    if (default_rc == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at:cat_create_app_tracker - failed to create memory for gRemoteConfig");
        return NULL;
    }
    memset(default_rc, 0, sizeof(cat_remote_config_t));
    default_rc->rc_version = 0;
    default_rc->cri = CAT_DEFAULT_CRI_IN_MN;

    default_rc->tracker_config.application_context = 1;
    default_rc->tracker_config.platform_context = 1;
    default_rc->tracker_config.screen_context = 1;
    default_rc->tracker_config.screen_view_enable = 1;
    default_rc->tracker_config.install_enable = 1;
    default_rc->tracker_config.exception_enable = 1;
    default_rc->tracker_config.user_click_enable = 1;
    default_rc->tracker_config.enable_periodic_heartbeat = 1;
    default_rc->tracker_config.periodic_heartbeat_delay = CAT_DEFAULT_PHB_DELAY_S;
    default_rc->tracker_config.periodic_heartbeat_interval = CAT_DEFAULT_PHB_INTERVAL_S;
    default_rc->tracker_config.lifecycle_enable = 1;
    default_rc->tracker_config.deep_link_context = 1;
    default_rc->tracker_config.deep_link_enable = 1;
    default_rc->tracker_config.anr_tracking = 1;
    default_rc->tracker_config.diagnostic_enable = 1;

    default_rc->nw_config.merge_endpoint = 1;
    default_rc->nw_config.endpoint = ccl_strdup(CAT_DEFAULT_APP_GATEWAY_URL);

    default_rc->ce_config.blocklist = NULL;
    default_rc->ce_config.blocklist_size = 0;

    default_rc->nw_config.encoding = ccl_strdup("none");
    default_rc->nw_req_config.enable = 0;
    default_rc->nw_req_config.blocklist = NULL;
    default_rc->nw_req_config.blocklist_size = 0;

    // char **network_blocklist = cat_util_get_default_network_block_list();
    return default_rc;
}

cJSON* cat_util_dictionary_to_json(ccl_dictionary_t* dict) {

    cJSON *json = NULL;

    if (dict) {
        int size = 0;
        ccl_entry_t **list = ccl_dictionary_entries(dict, &size);
        if (size > 0) {
            int i;
            int32_t *val;
            json = cJSON_CreateObject();
            for (i = 0; i < size; i++) {
                switch (list[i]->type) {
                    case CCL_DICT_TYPE_STRING:
                        cJSON_AddStringToObject(json, list[i]->key, list[i]->value);
                        break;
                    case CCL_DICT_TYPE_REAL:
                    case CCL_DICT_TYPE_NUMBER:
                        val = (int32_t *) list[i]->value;
                        cJSON_AddNumberToObject(json, list[i]->key, (double) *val);
                        break;
                    case CCL_DICT_TYPE_BOOL:
                        val = (int32_t *) list[i]->value;
                        if(val[0] == 1) {
                            cJSON_AddTrueToObject(json,list[i]->key);
                        } else {
                            cJSON_AddFalseToObject(json,list[i]->key);
                        }
                        break;
                    default:
                        ccl_console_log(CCL_LOG_LEVEL_INFO, "au:cat_util_dictionary_to_json - default");
                    // case CCL_DICT_TYPE_OBJECT:
                    // case CCL_DICT_TYPE_DICTIONARY:
                    // case CCL_DICT_TYPE_NULL:
                    // case CCL_DICT_TYPE_ARRAY:
                    // As of now these data types are not sending to this methdd, no need to handle.
                    // If needed later add it , TODO
                }
            }
            gPlatformIf->mem_free(list);
        }
    }
    else {
        ccl_console_log(CCL_LOG_LEVEL_WARN, "au:cat_util_dictionary_to_json: Empty attributes"); // This wont come.
    }

    return json;
}

int cat_util_get_feature_enable(cat_fetaure_type_t type) {
    int enable = 0;

    if (gCatRcLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gCatRcLock);
    }
    if(gRemoteConfig) {
        switch (type) {
            case CAT_FEATURE_APP_INSTALL:
                enable = gRemoteConfig->tracker_config.install_enable;
                break;
            case CAT_FEATURE_APP_INFO:
                enable = gRemoteConfig->tracker_config.application_context;
                break;
            case CAT_FEATURE_ANR:
                enable = gRemoteConfig->tracker_config.anr_tracking;
                break;
            case CAT_FEATURE_APP_ERROR:
                enable = gRemoteConfig->tracker_config.exception_enable;
                break;
            default:
                enable = 0;
                break;
        }
    }
    if (gCatRcLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gCatRcLock);
    }
    return enable;
}

int cat_util_validate_and_truncate(char* str, size_t max_len) {
    if (str == NULL) return 0;

    size_t len = strlen(str);

    // Check for empty string or exactly " "
    if (len == 0 || (len == 1 && str[0] == ' ')) {
        return 0;
    }

    // Truncate if longer than allowed
    if (len > max_len) {
        str[max_len] = '\0';
    }

    return 1;
}

const char* cat_util_get_language_string(cat_error_lang_t lang)
{
    const char * lang_string = NULL;
    switch (lang) {
        case CAT_ERROR_LANG_JAVA:
            lang_string = "JAVA";
            break;
        case CAT_ERROR_LANG_SCALA:
            lang_string = "SCALA";
            break;
        case CAT_ERROR_LANG_KOTLIN:
            lang_string = "KOTLIN";
            break;
        case CAT_ERROR_LANG_GROOVY:
            lang_string = "GROOVY";
            break;
        case CAT_ERROR_LANG_RUBY:
            lang_string = "RUBY";
            break;
        case CAT_ERROR_LANG_GOLANG:
            lang_string = "GOLANG";
            break;
        case CAT_ERROR_LANG_JAVASCRIPT:
            lang_string = "JAVASCRIPT";
            break;
        case CAT_ERROR_LANG_PHP:
            lang_string = "PHP";
            break;
        case CAT_ERROR_LANG_PYTHON:
            lang_string = "PYTHON";
            break;
        case CAT_ERROR_LANG_OBJECTIVEC:
            lang_string = "OBJECTIVEC";
            break;
        case CAT_ERROR_LANG_SWIFT:
            lang_string = "SWIFT";
            break;
        case CAT_ERROR_LANG_LUA:
            lang_string = "LUA";
            break;
        case CAT_ERROR_LANG_RUST:
            lang_string = "RUST";
            break;
        case CAT_ERROR_LANG_HASKELL:
            lang_string = "HASKELL";
            break;
        case CAT_ERROR_LANG_CLOJURE:
            lang_string = "CLOJURE";
            break;
        case CAT_ERROR_LANG_ERLANG:
            lang_string = "ERLANG";
            break;
        case CAT_ERROR_LANG_ELIXIR:
            lang_string = "ELIXIR";
            break;
        case CAT_ERROR_LANG_CRYSTAL:
            lang_string = "CRYSTAL";
            break;
        case CAT_ERROR_LANG_PONY:
            lang_string = "PONY";
            break;
        case CAT_ERROR_LANG_NIM:
            lang_string = "NIM";
            break;
        case CAT_ERROR_LANG_C:
            lang_string = "C";
            break;
        case CAT_ERROR_LANG_CPLUSPLUS:
            lang_string = "CPLUSPLUS";
            break;
        case CAT_ERROR_LANG_CSHARP:
            lang_string = "CSHARP";
            break;
        case CAT_ERROR_LANG_ACTIONSCRIPT:
            lang_string = "ACTIONSCRIPT";
            break;
        default:
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "au:cat_util_get_language_string - Invalid language type: %d", lang);
            lang_string = "INVALID";
            break;
    }
    return lang_string;
}
