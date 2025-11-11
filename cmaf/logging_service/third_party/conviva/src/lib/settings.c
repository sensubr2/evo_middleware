#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "settings.h"
#include "session.h"
#include "dictionary.h"
#include "app_utils.h"

extern ccl_platform_t *gPlatformIf;

extern ccl_session_t *mGlobalSessionIPv4;
extern ccl_session_t *mGlobalSessionIPv6;

ccl_settings_t *gSettings = NULL;
char gIPv4_gateway_url[CCL_MAX_URL_LENGTH];
char gIPv6_gateway_url[CCL_MAX_URL_LENGTH];

static char _gClientId[CCL_MAX_CLIENT_ID_LENGTH + 1];
char *gClientId = &_gClientId[0];

static char _gCustomerKey[CCL_MAX_CUSTOMER_ID_LENGTH + 1];
char *gCustomerKey = &_gCustomerKey[0];

int gPlayerInstanceId = 0;
int gAppEventIndex = 0;
char *gUserId = NULL;
char *gAppId = NULL;


int isValidClientId(const char *clientId) {

    int i, dotCount, valid, len;
    char id_char;

    if(clientId == NULL) {
        return 0;
    }

    valid    = 0;
    dotCount = 0;
    len = (int)strlen(clientId);
    if(len > CCL_MAX_CLIENT_ID_LENGTH) {
        //It is not valid deviceID
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "Ignore clientId :: too long");
        return 0;
    }

    for(i = 0; i < len; i ++) {
        id_char =  clientId[i];
        if(id_char == '.') {
            dotCount ++;
            continue;
        }

        //isdigit()
        if((id_char >= 48) && (id_char <= 57)) {
           valid  = 1;
        }else{
           ccl_console_log(CCL_LOG_LEVEL_ERROR, "Ignore clientId :: Invalid character");
           valid = 0;
           break;
        }
    }

    if(valid && dotCount == 3) {
        //DeviceId is valid
        return 1;
    }
    else{
        //It is not valid deviceID
        return 0;
    }
}

#ifndef BUILD_APP_ONLY
static ccl_session_t *ccl_create_ip_session(ccl_session_type_t session_type, char *domain)
{
    ccl_session_info_t sInfo;
    ccl_session_t *ipGlobalSession;
    ccl_content_info_t *content_info = ccl_content_info_create();

    ccl_dictionary_t	*tags = ccl_dictionary_create();
    ccl_dictionary_put(tags, "c3.IPV4IPV6Collection", "T");
    ccl_dictionary_put(tags, "c3.domain", domain);
    content_info->tags = tags;

    sInfo.session_type = session_type;

    ipGlobalSession = ccl_session_allocate(&sInfo, content_info);

    if(ipGlobalSession) {
        ccl_session_start(ipGlobalSession);
    }

    ccl_dictionary_destroy(tags);
    ccl_content_info_destroy(content_info);

    return ipGlobalSession;
}

/// This function is used to create hinted global sessions
void ccl_create_hinted_global_session()
{
    char domain_ipv4[CCL_MAX_URL_LENGTH] = {0};
    char domain_ipv6[CCL_MAX_URL_LENGTH] = {0};

    if (gSettings && strstr(gSettings->gateway_url, CCL_DEFAULT_TESTONLY_GATEWAY)) {
        snprintf(domain_ipv4, sizeof(domain_ipv4),
                "%s.%s", "ipv4", CCL_DEFAULT_TESTONLY_GATEWAY);

        snprintf(domain_ipv6, sizeof(domain_ipv6),
                "%s.%s", "ipv6", CCL_DEFAULT_TESTONLY_GATEWAY);
    } else {
        snprintf(domain_ipv4, sizeof(domain_ipv4),
                "%s.%s", "ipv4", CCL_DEFAULT_CWS_GATEWAY);

        snprintf(domain_ipv6, sizeof(domain_ipv6),
                "%s.%s", "ipv6", CCL_DEFAULT_CWS_GATEWAY);
    }

    if (!mGlobalSessionIPv4) {
        mGlobalSessionIPv4 = ccl_create_ip_session(CCL_SESSION_GLOBAL_IPV4, domain_ipv4);
    }

    if (!mGlobalSessionIPv6) {
        mGlobalSessionIPv6 = ccl_create_ip_session(CCL_SESSION_GLOBAL_IPV6, domain_ipv6);
    }

    return;
}
#endif /*BUILD_APP_ONLY*/

static void load_callback(int status, const char *data, unsigned int length)
{
    ccl_dictionary_t *tbl, *rc;
    char *sval;
    void *pval;
    if (status == CCL_ERROR) {
        const char *tmp = (data && length) ? data :
            "Error: load_data() in the platform interface returns an error";
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "load_callback - [%s]", tmp);
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "load_callback - no local data available");
        cat_util_set_last_rc_update_time(0);
        return;
    }

    if (!data || !*data || !length) return;

    tbl = ccl_dictionary_from_json(data);

    if (!tbl) return;
    sval = (char *) ccl_dictionary_get(tbl, "clid");
    if (sval) {
        if (isValidClientId(sval)) {
            snprintf(gClientId, sizeof(_gClientId), "%s", sval);
        } else {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "load_callback - Ignore invalid clientId [%s]", gClientId);
        }
    } else {
       ccl_console_log(CCL_LOG_LEVEL_DEBUG, "load_callback - clientId not found in storage");
    }
        
    rc = (ccl_dictionary_t*) ccl_dictionary_get(tbl,"remote_config");
    if(rc) {
        // convert rc to string and store
        char *json = ccl_dictionary_to_json(rc);
        if(json) {
            cat_util_remove_escape_chars(json);
            gJsonRemoteConfig = json;
        }
        // create memory if it does not have one
        if(gRemoteConfig == NULL) {
            gRemoteConfig = cat_util_get_default_config();
        }
        if(gRemoteConfig) {
            cat_parse_remote_config(rc, gRemoteConfig);
            cat_util_configure_app_gw_url();
        } else {
            ccl_console_log(CCL_LOG_LEVEL_DEBUG, "load_callback - gRemoteConfig is NULL");
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "load_callback - remote_config not found in storage");
    }

    pval = ccl_dictionary_tget(tbl, "rc_last_epoch");
    if (pval) {
        uint64_t update_time = strtoull(pval, NULL, 0);
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "load_callback - rc_last_epoch: %" PRIu64, update_time);
        cat_util_set_last_rc_update_time(update_time);
    } else {
       ccl_console_log(CCL_LOG_LEVEL_DEBUG, "load_callback - last_rc_epoch not found in storage");
    }
    ccl_dictionary_destroy(tbl);

    ccl_console_log(CCL_LOG_LEVEL_INFO, "load_data() in the platform interface succeeded");

#ifndef BUILD_APP_ONLY
    if (gClientId[0]) {
        ccl_create_hinted_global_session();
    }
#endif/*!BUILD_APP_ONLY*/
}

int ccl_settings_init(const char *customerKey, const ccl_settings_t *settings)
{
    if(customerKey == NULL) {
        return -1;
    }

    gSettings = (ccl_settings_t *) gPlatformIf->mem_alloc(sizeof(ccl_settings_t));
    if (gSettings == NULL) {
        return -1;
    }
    memset(gSettings, 0, sizeof(ccl_settings_t));

    if (settings != NULL) {
        if (settings->gateway_url[0]) { //Valid

            if(!(strcmp(settings->gateway_url, CCL_DEFAULT_SCU_GATEWAY_URL)) ||
                   !(strcmp(settings->gateway_url, CCL_DEFAULT_NON_SCU_GATEWAY_URL))) {

                ccl_console_log(CCL_LOG_LEVEL_ERROR,
                       "Gateway url should not be set to [%s] therefore this call is ignored ", settings->gateway_url);
                //Overwrite default URL to coustomer specific Gateway.
                snprintf(gSettings->gateway_url, sizeof(gSettings->gateway_url),
                         CCL_CUSTOMER_SPEC_GATEWAY_URL_PATTERN, customerKey, CCL_DEFAULT_CWS_GATEWAY);

                ccl_console_log(CCL_LOG_LEVEL_INFO, "Gateway url set to [%s]", gSettings->gateway_url);

            }else{
                int len;

                //Customer specific.
                len = snprintf(gSettings->gateway_url,
                                sizeof(gSettings->gateway_url), "%s", settings->gateway_url);
                if (gSettings->gateway_url[len-1] == '/') {
                    gSettings->gateway_url[len-1] = 0;
                }
            }
        } else { //No gateway.
            snprintf(gSettings->gateway_url, sizeof(gSettings->gateway_url),
                    CCL_CUSTOMER_SPEC_GATEWAY_URL_PATTERN, customerKey, CCL_DEFAULT_CWS_GATEWAY);
        }

        if (strstr(gSettings->gateway_url, CCL_DEFAULT_TESTONLY_GATEWAY)) {
            //Touchstone URL
            snprintf(gIPv4_gateway_url, sizeof(gIPv4_gateway_url),
                    CCL_CUSTOMER_SPEC_HINTED_GATEWAY_URL_PATTERN, customerKey,
                    "ipv4", CCL_DEFAULT_TESTONLY_GATEWAY);

            snprintf(gIPv6_gateway_url, sizeof(gIPv6_gateway_url),
                    CCL_CUSTOMER_SPEC_HINTED_GATEWAY_URL_PATTERN, customerKey,
                    "ipv6", CCL_DEFAULT_TESTONLY_GATEWAY);
        } else {
            // Production URL
            snprintf(gIPv4_gateway_url, sizeof(gIPv4_gateway_url),
                    CCL_CUSTOMER_SPEC_HINTED_GATEWAY_URL_PATTERN, customerKey,
                    "ipv4", CCL_DEFAULT_CWS_GATEWAY);

            snprintf(gIPv6_gateway_url, sizeof(gIPv6_gateway_url),
                    CCL_CUSTOMER_SPEC_HINTED_GATEWAY_URL_PATTERN, customerKey,
                    "ipv6", CCL_DEFAULT_CWS_GATEWAY);
        }

        gSettings->heartbeat_interval = settings->heartbeat_interval;
        gSettings->player_poll_interval = settings->player_poll_interval;
        gSettings->log_level = settings->log_level;
        gSettings->enable_player_state_inference = settings->enable_player_state_inference;
    } else {
        snprintf(gSettings->gateway_url, sizeof(gSettings->gateway_url),
                    CCL_CUSTOMER_SPEC_GATEWAY_URL_PATTERN, customerKey, CCL_DEFAULT_CWS_GATEWAY);
        gSettings->heartbeat_interval = CCL_DEFAULT_HEARTBEAT_INTERVAL;
        gSettings->player_poll_interval = CCL_DEFAULT_PLAYER_POLL_INTERVAL;
        gSettings->log_level = CCL_DEFAULT_LOG_LEVEL;
        gSettings->enable_player_state_inference = 0;
    }

    snprintf(gCustomerKey, sizeof(_gCustomerKey), "%s", customerKey);

    if (gPlatformIf->rand) {
        gPlayerInstanceId = gPlatformIf->rand();
    }

    if (gPlatformIf->load_data) {
        gPlatformIf->load_data(load_callback);
    }
    ccl_console_log(CCL_LOG_LEVEL_INFO,
                    "gateway=%s hearbeat=%d(ms), monitor=%d(ms), pht monitoring=%s",
                    gSettings->gateway_url,
                    gSettings->heartbeat_interval,
                    gSettings->player_poll_interval,
                    gSettings->enable_player_state_inference ? "true" : "false");

    return 0;
}

static void save_data_callback(int status, const char *error, unsigned int length)
{
    if (status != CCL_SUCCESS) {
        const char *tmp = (error && length) ? error :
            "Error: save_data() in the platform interface returns an error";
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "%s", tmp);
    }
}

void ccl_save_data(void)
{
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "set: ccl_save_data ++");
    if (*gClientId) {
        char *buf = NULL;
        if(!isValidClientId(gClientId)) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_save_data - Invalid ClientId [%s] to Save ", gClientId);
            return;
        }
        else {
            char *rc_str = cat_util_get_rc_as_str();
            if(rc_str) {
                int required_len = strlen(gClientId) + strlen(rc_str) + CAT_MAX_IID_LENGTH + 100; //100 for buffer

                buf = (char*)gPlatformIf->mem_alloc(required_len);
                if (!buf) {
                    ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_save_data - Memory allocation failed");
                    gPlatformIf->mem_free(rc_str);
                    return;
                }
                char temp[CAT_MAX_IID_LENGTH] = {0};
                sprintf(temp,"%" PRIu64, gRcLastEpoch);
                snprintf(buf, required_len,"{\"clid\":\"%s\",\"remote_config\":%s,\"rc_last_epoch\":\"%s\"}",gClientId, rc_str, temp);
                gPlatformIf->mem_free(rc_str);
            } else {
                int required_len = strlen(gClientId) + 100; //100 for buffer
                buf = (char *)gPlatformIf->mem_alloc(required_len);
                ccl_console_log(CCL_LOG_LEVEL_INFO, "set: ccl_save_data - no remote config available - saving only clid");
                snprintf(buf, required_len,"{\"clid\":\"%s\"}",gClientId);
            }
        }
        if (gPlatformIf->save_data) {
            gPlatformIf->save_data(buf, (unsigned int) strlen(buf), save_data_callback);
            gPlatformIf->mem_free(buf);
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "set: ccl_save_data - clid is not set");
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "set: ccl_save_data --");
}

void ccl_settings_cleanup(void)
{
    if(gSettings) {
        gPlatformIf->mem_free(gSettings);
        gSettings = NULL;
    }
}
