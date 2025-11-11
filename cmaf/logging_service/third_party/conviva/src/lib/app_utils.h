#ifndef APPUTILS_H
#define APPUTILS_H

#include "remote_config.h"
#include "cJSON.h"


#define CAT_MAX_PAYLOAD_SIZE                1024*1024 //1MB


char* cat_util_generate_clid(void);

char* cat_util_json_stringify(char* json);

int cat_util_get_init_flag(void);

void cat_util_set_init_flag(int value);

void cat_util_format_string(char* input);

char* cat_util_get_rc_as_str();

void cat_util_set_rc(char *new_conf);

int cat_util_get_rc_ver();

uint64_t cat_util_get_rc_cri();

uint64_t cat_util_get_last_rc_update_time();

void cat_util_set_last_rc_update_time(uint64_t epoch);

void cat_util_rc_release_memory(cat_remote_config_t *gRemoteConfig);

int cat_util_get_phb_enable();

int cat_util_get_phb_interval();

int cat_util_get_phb_delay();

void cat_util_set_rc_fetch_status(int status);

int cat_util_get_rc_fetch_status();

int cat_util_get_screen_view_enable();

int cat_util_is_event_blocked(const char *name);

int cat_util_get_screen_context_enable();

void cat_util_configure_app_gw_url();

char* cat_util_get_app_gw_url();

cat_remote_config_t* cat_util_get_default_config();

void cat_util_remove_escape_chars(char *str);

int cat_util_check_network_req_blocked(char *name);

cJSON* cat_util_dictionary_to_json(ccl_dictionary_t* dict);

typedef enum cat_fetaure_type {
    CAT_FEATURE_APP_INSTALL,
    CAT_FEATURE_APP_INFO,
    CAT_FEATURE_ANR,
    CAT_FEATURE_APP_ERROR
}cat_fetaure_type_t;

int cat_util_get_feature_enable(cat_fetaure_type_t type);

int cat_util_validate_and_truncate(char* str, size_t max_len);

int cat_util_get_encoding();

const char* cat_util_get_language_string(cat_error_lang_t lang);

#endif /* APPUTILS_H*/

/// @}
