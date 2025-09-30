#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "session.h"
#include "dictionary.h"

extern ccl_platform_t *gPlatformIf;

ccl_settings_t *gSettings = NULL;

static char _gClientId[CCL_MAX_CLIENT_ID_LENGTH + 1];
char *gClientId = &_gClientId[0];

static char _gCustomerKey[CCL_MAX_CUSTOMER_ID_LENGTH + 1];
char *gCustomerKey = &_gCustomerKey[0];

int gPlayerInstanceId = 0;

static int isValidClientId(const char *clientId) {

    int i, dotCount, valid, len;
    char id_char;

    if(clientId == NULL) {
        return 0;
    }

    valid    = 0;
    dotCount = 0;
    len = strlen(clientId);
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
        if((id_char >= 48 && id_char <= 57) || (id_char == '.')) {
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


static void load_callback(int status, const char *data, unsigned int length)
{
    ccl_dictionary_t *tbl;
    const char *sval;

    if (status == CCL_ERROR) {
        const char *tmp = (data && length) ? data :
            "Error: load_data() in the platform interface returns an error";
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "%s", tmp);
        return;
    }

    if (!data || !*data || !length) return;

    tbl = ccl_dictionary_from_json(data);

    if (!tbl) return;

    sval = ccl_dictionary_get(tbl, "clid");
    if (sval) {
        if (isValidClientId(sval)) {
            snprintf(gClientId, sizeof(_gClientId), "%s", sval);
        } else {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "Ignore invalid clientId [%s]", gClientId);
        }
    } else {
       ccl_console_log(CCL_LOG_LEVEL_DEBUG, "clientId not found in storage");
    }

    ccl_dictionary_destroy(tbl);

    ccl_console_log(CCL_LOG_LEVEL_INFO, "load_data() in the platform interface succeeded");
}

int ccl_settings_init(const char *customerKey, const ccl_settings_t *settings)
{
    int len = 0;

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

    gPlayerInstanceId = gPlatformIf->rand();

    gPlatformIf->load_data(load_callback);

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
    if (status == CCL_SUCCESS) {
        ccl_console_log(CCL_LOG_LEVEL_INFO,
                        "save_data() in the platform interface returns success");
    } else {
        const char *tmp = (error && length) ? error :
            "Error: save_data() in the platform interface returns an error";
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "%s", tmp);
    }
}

void ccl_save_client_id(void)
{
    if (*gClientId) {
        if(!isValidClientId(gClientId)) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "Invalid ClientId [%s] to Save ", gClientId);
            return;
        }
        char buf[CCL_BUFSIZE] = {0};
        snprintf(buf, sizeof(buf),"{\"clid\":\"%s\"}", gClientId);
        gPlatformIf->save_data(buf, (unsigned int) strlen(buf), save_data_callback);
    }
}

void ccl_settings_cleanup(void)
{
    gPlatformIf->mem_free(gSettings);
}
