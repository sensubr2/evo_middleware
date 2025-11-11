#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "settings.h"
// #include "app_tracker.h"
#include "app_constants.h"
#include "app_utils.h"
#include "protocol.h"


extern ccl_platform_t *gPlatformIf;
void *gGlobalVarLock = NULL;

cJSON *gCustomTags = NULL;

char* cat_create_event_payload(void *event_info);

void cat_http_emitter_response(int status, void *http_data,
    const char *response, unsigned int response_length)
{
    (void)http_data; //unused variable
    (void)response_length; // unsued variable
    // Printing the logs - Dont try to print the http_data as it is binary data for gzip enabled requests.
    if (status != 0) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_http_emitter_response - HTTP request failed with status: %d", status);
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: cat_http_emitter_response - response: %s", response);
        return;
    }
}

void cat_update_custom_tags(void *tag) {

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    cJSON *incoming = (cJSON *) tag;

    if (gCustomTags == NULL) {
        // Directly assign if no existing global tags
        gCustomTags = cJSON_Duplicate(incoming, 1);
    } else {
        printf("\n inside existing customTags");
        // Merge keys from `incoming` into `gCustomTags`, replacing if key exists
        cJSON *item = NULL;
        cJSON_ArrayForEach(item, incoming) {
            if (!item->string) continue;

            if (item->type == cJSON_NULL) continue;
            // if (item->type == cJSON_String && (item->valuestring == NULL || item->valuestring[0] == 0)) continue;

            cJSON *existing = cJSON_GetObjectItem(gCustomTags, item->string);
            if (existing) {
                // Replace value
                printf("\n value exists :%s",item->string);
                cJSON_ReplaceItemInObject(gCustomTags, item->string, cJSON_Duplicate(item, 1));
            } else {
                // Add new key
                cJSON_AddItemToObject(gCustomTags, item->string, cJSON_Duplicate(item, 1));
            }
        }
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
}

void cat_unset_custom_tag(char* keys[], int key_count) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_custom_tag ++");

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    if (gCustomTags == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_custom_tag custom_tag is NULL --\n");
        return;
    }

    for (int i = 0; i < key_count; ++i) {
        if (keys[i] == NULL || keys[i][0] == 0 || strcmp(keys[i]," ") == 0 ) {
            continue;
        }

        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_custom_tag key: %s\n", keys[i]);
        cJSON_DeleteItemFromObject(gCustomTags, keys[i]);
        gPlatformIf->mem_free(keys[i]);
    }
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    gPlatformIf->mem_free(keys);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_custom_tag --");

}

void cat_unset_all_custom_tags() {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_all_custom_tags ++");

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    if(gCustomTags != NULL) {
        cJSON_Delete(gCustomTags);
        gCustomTags = NULL;
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_unset_all_custom_tags --");
}

void cat_update_user_id(void *uid) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_update_user_id ++");

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    if(gUserId == NULL) {
        gUserId = ccl_strdup(uid);
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_update_user_id - setting first time :%s",gUserId);
    }
    else if(strcmp(gUserId, uid)){
        gPlatformIf->mem_free(gUserId);
        gUserId = ccl_strdup(uid);
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_update_user_id - new value set :%s",gUserId);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "at: cat_update_user_id - same user ID");
    }

    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_update_user_id --");
}

void handle_app_events(void *evt_data)
{
    cat_event_info_t *event;
    char *event_payload = NULL;
    char* remote_config = NULL;
    char **keys = NULL;
    int count = 0;


    if(evt_data == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - null event_data");
        return;
    }
    event = (cat_event_info_t*)evt_data;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:handle_app_events ++ event:%d", event->evt_type);

    switch(event->evt_type) {
        // Internal triggered events 
        case CAT_INT_EVT_APP_INIT:
        case CAT_INT_EVT_PHB:
        case CAT_INT_EVT_VIDEO_TO_APP:
        // External Triggered events
        case CAT_EXT_EVT_CUSTOM:
        case CAT_EXT_EVT_SCREEN_VIEW:
        case CAT_EXT_EVT_NW_REQ:
        case CAT_EXT_EVT_APP_INSTALL:
        case CAT_EXT_EVT_ANR:
        case CAT_EXT_EVT_APP_ERROR:
            event_payload = cat_create_event_payload(evt_data);
            break;
        // Internal Event
        case CAT_INT_EVT_RC_UPDATE:
            remote_config = (char*) event->evt_data;
            cat_util_format_string(remote_config);
            int rc_version = cat_util_get_rc_ver();
            int ret = cat_check_rc_update(remote_config, rc_version);

            if(ret == CAT_SUCCESS) {
                cat_util_set_rc(remote_config);
            } else {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "at: handle_app_events - cat_check_rc_update returned false");
            }
            // Update the fetch in progress
            cat_util_set_rc_fetch_status(0);
            break;
        case CAT_EXT_SET_TAG:
            cat_update_custom_tags(event->evt_data); // should not delete the evt_data memory.
            break;
        case CAT_EXT_UNSET_TAG:
            keys = (char**) event->evt_data;
            count = event->evt_occur_time;
            cat_unset_custom_tag(keys, count);
            break;
        case CAT_EXT_CLEAR_TAG:
            cat_unset_all_custom_tags();
            break;
        case CAT_EXT_SET_UID:
            cat_update_user_id(event->evt_data);
            break;
        default:
            ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - invalid event");
            event_payload = NULL;
    }

    if (event_payload != NULL) {
        // TODO move this below logic to the emitter module for further process,
        unsigned int timeout = 5000;
        unsigned int payload_len = (unsigned int) strlen(event_payload);
        if(payload_len > CAT_MAX_PAYLOAD_SIZE) {
            gPlatformIf->mem_free(event_payload);
            ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - payload size :%d is greater than 1MB", payload_len);
            return;
        }

        char *url = cat_util_get_app_gw_url();
        if(url == NULL) {
            gPlatformIf->mem_free(event_payload);
            ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - url is null from cat_util_get_app_gw_url");
            return;
        }
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:handle_app_events - payload:%s", event_payload);

        int gzip_compress = cat_util_get_encoding();

        if(gzip_compress && gPlatformIf->get_encoded_data) {
            // Gzip is enabled, compress the payload
            ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:handle_app_events - gzip compressing the payload");
            int output_len;
            char *compressed_payload = gPlatformIf->get_encoded_data(event_payload,payload_len, CCL_GZIP_COMPRESSION, &output_len);
            gPlatformIf->mem_free(event_payload);
            if(compressed_payload == NULL && output_len == 0) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - failed to gzip compress the payload");
                return;
            }
            ccl_http_request_t http_req;
            http_req.url = ccl_strdup(url);
            gPlatformIf->mem_free(url);
            http_req.content_type = ccl_strdup("application/json");
            http_req.data = compressed_payload;
            // http_req.data = event_payload; // Use the original payload for now
            http_req.data_len = output_len;
            http_req.timeout_secs = timeout / 1000; // convert ms to seconds
            http_req.cbk_func = cat_http_emitter_response;
            http_req.header_count = 1;
            http_req.header_keys = (char **) gPlatformIf->mem_alloc(sizeof(char*) * http_req.header_count);
            http_req.header_values = (char **) gPlatformIf->mem_alloc(sizeof(char*) * http_req.header_count);
            if (http_req.header_keys == NULL || http_req.header_values == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:handle_app_events - failed to allocate memory for headers");
                gPlatformIf->mem_free(compressed_payload);
                gPlatformIf->mem_free(http_req.header_keys);
                gPlatformIf->mem_free(http_req.header_values);
                gPlatformIf->mem_free(http_req.url);
                gPlatformIf->mem_free(http_req.content_type);
                return;
            }
            http_req.header_keys[0] = ccl_strdup("Content-Encoding");
            http_req.header_values[0] = ccl_strdup("gzip");

            gPlatformIf->http_post_with_headers(&http_req);

            // free all the memory.
            if(http_req.url != NULL) gPlatformIf->mem_free(http_req.url);
            if(http_req.content_type) gPlatformIf->mem_free(http_req.content_type);
            if(compressed_payload != NULL) gPlatformIf->mem_free(compressed_payload);
            if(http_req.header_keys != NULL) {
                for(int i = 0; i < http_req.header_count; i++) {
                    if(http_req.header_keys[i] != NULL) gPlatformIf->mem_free((void*)http_req.header_keys[i]);
                    if(http_req.header_values[i] != NULL) gPlatformIf->mem_free((void*)http_req.header_values[i]);
                }
                gPlatformIf->mem_free(http_req.header_keys);
                gPlatformIf->mem_free(http_req.header_values);
            }
        } else {
            // Gzip is disabled, send the payload as is.
            ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:handle_app_events - sending the payload as is");
            // Create a http request and send the payload
            gPlatformIf->http_post_request(url, "application/json",
                event_payload,
                payload_len,
                timeout,
                cat_http_emitter_response,
                (void *) (unsigned long int) 0);

            if(event_payload != NULL ) gPlatformIf->mem_free(event_payload);
            if(url != NULL ) gPlatformIf->mem_free(url);
        }
    }
    // release the event memory 
    if(event->evt_type == CAT_EXT_UNSET_TAG || event->evt_type == CAT_EXT_CLEAR_TAG) {
        // CAT_EXT_UNSET_TAG - **keys memory gets freed inside the function, no need to delete here.
        // CAT_EXT_CLEAR_TAG - no event data would be available here.
    }
    else if (event && event->evt_data) {
        gPlatformIf->mem_free(event->evt_data);
    }
    if(event) {
        gPlatformIf->mem_free(event);
    }
    ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:handle_app_events --");
}

cJSON* cat_create_clid_context()
{
    char *temp_value;
    static int event_index = 0;

    cJSON *clid_data = cJSON_CreateObject();
    cJSON *clid_context = cJSON_CreateObject();

    temp_value = gPlatformIf->mem_alloc(CAT_MAX_IID_LENGTH);
    if(temp_value == NULL) {
        cJSON_Delete(clid_data);
        cJSON_Delete(clid_context);
        return NULL;;
    }

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    // clid data
    cJSON_AddStringToObject(clid_data, KEY_CLID, gClientId);

    memset(temp_value,0,CAT_MAX_IID_LENGTH);
    sprintf(temp_value,"%d",gPlayerInstanceId);

    cJSON_AddStringToObject(clid_data, KEY_IID, temp_value);
    if(temp_value != NULL) gPlatformIf->mem_free(temp_value);

    cJSON_AddStringToObject(clid_data, KEY_CUSTOMER_KEY, gCustomerKey);
    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    cJSON_AddNumberToObject(clid_data, KEY_EVENT_INDEX, event_index);
    event_index++;
    // update event_index if the value reaches max value
    if(event_index >= INT32_MAX) {
        event_index = 0;
    }
    cJSON_AddStringToObject(clid_context, KEY_SC, CLID_SCHEMA);
    cJSON_AddItemToObject(clid_context, KEY_DT, clid_data);

    return clid_context;
}

cJSON* cat_create_metadata_context()
{
    const char *device_type = NULL;
    const char *device_category = NULL;

    cJSON *dic = cJSON_CreateObject();
    cJSON *context_data = cJSON_CreateObject();

    cJSON_AddStringToObject(dic, "sch", CCL_PLATFORM_METADATA_SCHEMA_ECO);
    device_category = device_category_to_string(gProtocol->platform_metadata->device_category);
    if (device_category != NULL) {
        cJSON_AddStringToObject(dic, "cat", device_category);
    }else{
        char temp[20];
        sprintf(temp, "INVALID: %d",gProtocol->platform_metadata->device_category);
        cJSON_AddStringToObject(dic, "cat", temp);
    }

    if (gProtocol->platform_metadata->operating_system_name[0]) {
        cJSON_AddStringToObject(dic, "os", gProtocol->platform_metadata->operating_system_name);
    }
    if (gProtocol->platform_metadata->operating_system_version[0]) {
        cJSON_AddStringToObject(dic, "osv", gProtocol->platform_metadata->operating_system_version);
    }
    device_type = device_type_to_string(gProtocol->platform_metadata->device_type);
    if (device_type != NULL) {
        cJSON_AddStringToObject(dic, "dvt", device_type);
    }
    if (gProtocol->platform_metadata->device_brand[0]) {
        cJSON_AddStringToObject(dic, "dvb", gProtocol->platform_metadata->device_brand);
    }
    if (gProtocol->platform_metadata->device_manufacturer[0]) {
        cJSON_AddStringToObject(dic, "dvma", gProtocol->platform_metadata->device_manufacturer);
    }
    if (gProtocol->platform_metadata->device_model[0]) {
        cJSON_AddStringToObject(dic, "dvm", gProtocol->platform_metadata->device_model);
    }
    if (gProtocol->platform_metadata->device_version[0]) {
        cJSON_AddStringToObject(dic, "dvv", gProtocol->platform_metadata->device_version);
    }
    // m, v, did , dt, dm - values not available
    if (gProtocol->platform_metadata->framework_name[0]) {
        cJSON_AddStringToObject(dic, "fw", gProtocol->platform_metadata->framework_name);
    }
    if (gProtocol->platform_metadata->framework_version[0]) {
        cJSON_AddStringToObject(dic, "fwv", gProtocol->platform_metadata->framework_version);
    }
    // br, brv - values not available
    cJSON_AddStringToObject(context_data, KEY_SC, PLATFORM_METADATA_CONTEXT_SCHEMA);
    cJSON_AddItemToObject(context_data, KEY_DT, dic);

    return context_data;
}

cJSON* cat_create_screen_context()
{

    if(!cat_util_get_screen_context_enable()) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_create_screen_context - screenContext is not enabled in RC");
        return NULL;
    }
    if (!gScreenInfo) {
        return NULL;
    }
    if(!gScreenInfo->screen_title) {
        return NULL;
    }

    cJSON *dic = cJSON_CreateObject();
    cJSON *context_data = cJSON_CreateObject();

    if (gScreenInfo->screen_title[0])
        cJSON_AddStringToObject(dic, "name", gScreenInfo->screen_title);

    if (gScreenInfo->screen_id && gScreenInfo->screen_id[0])
        cJSON_AddStringToObject(dic, "id", gScreenInfo->screen_id);
    
    if (gScreenInfo->screen_type && gScreenInfo->screen_type[0])
        cJSON_AddStringToObject(dic, "type", gScreenInfo->screen_type);

    cJSON_AddStringToObject(context_data, KEY_SC, SCREEN_CONTEXT_SCHEMA);
    cJSON_AddItemToObject(context_data, KEY_DT, dic);

    return context_data;
}

cJSON* cat_create_application_context()
{
    if(!cat_util_get_feature_enable(CAT_FEATURE_APP_INFO)) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG,"eh:cat_create_application_context - applicationContext is not enabled in RC");
        return NULL;
    }

    cJSON *context = NULL;
    cJSON *context_data = NULL;

    // set the application info
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }

    if(gAppInfo.app_build[0] != 0) {
        context_data= cJSON_CreateObject();
        cJSON_AddStringToObject(context_data, "build", gAppInfo.app_build);
        if(gAppInfo.app_version[0] != 0) {
            cJSON_AddStringToObject(context_data, "version", gAppInfo.app_version);
        }

        context = cJSON_CreateObject();
        cJSON_AddStringToObject(context, KEY_SC, APPLICATION_CONTEXT_SCHEMA);
        cJSON_AddItemToObject(context, KEY_DT, context_data);
    }

    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    return context;
}

cJSON* cat_create_app_load_context()
{

    cJSON *context_data = NULL;
    cJSON *context = NULL;

    // set the application info
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    if(gAppInfo.app_load_start > 0 && gAppInfo.app_load_end > 0) {
        context_data = cJSON_CreateObject();
        cJSON_AddNumberToObject(context_data, "ls", gAppInfo.app_load_start);
        cJSON_AddNumberToObject(context_data, "le", gAppInfo.app_load_end);

        context = cJSON_CreateObject();
        cJSON_AddStringToObject(context, KEY_SC, APP_LOAD_CONTEXT_SCHEMA);
        cJSON_AddItemToObject(context, KEY_DT, context_data);
    }
    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    return context;
}

int cat_update_screen_view_context (cat_screen_info_t *screen_info) {

    if (!gScreenInfo)
        return CCL_ERROR;

    /* Same screen */
    if(gScreenInfo->screen_title && strcmp(gScreenInfo->screen_title,screen_info->screen_name) == 0) return CCL_ERROR;

    if(gScreenInfo->prev_screen_title != NULL){
        gPlatformIf->mem_free(gScreenInfo->prev_screen_title);
        gScreenInfo->prev_screen_title = NULL;
    }
    if(gScreenInfo->screen_title){
        gScreenInfo->prev_screen_title = ccl_strdup(gScreenInfo->screen_title);
        gPlatformIf->mem_free(gScreenInfo->screen_title);
        gScreenInfo->screen_title = NULL;
    }
    else {
        gScreenInfo->prev_screen_title = NULL;
    }

    if(gScreenInfo->prev_screen_id != NULL){
        gPlatformIf->mem_free(gScreenInfo->prev_screen_id);
        gScreenInfo->prev_screen_id = NULL;
    }
    if(gScreenInfo->screen_id){
        gScreenInfo->prev_screen_id = ccl_strdup(gScreenInfo->screen_id);
        gPlatformIf->mem_free(gScreenInfo->screen_id);
        gScreenInfo->screen_id = NULL;
    }
    else{
        gScreenInfo->prev_screen_id  = NULL;
    }

    if(gScreenInfo->prev_screen_type != NULL){
        gPlatformIf->mem_free(gScreenInfo->prev_screen_type);
        gScreenInfo->prev_screen_type = NULL;
    }
    if(gScreenInfo->screen_type){
        gScreenInfo->prev_screen_type = ccl_strdup(gScreenInfo->screen_type);
        gPlatformIf->mem_free(gScreenInfo->screen_type);
        gScreenInfo->screen_type = NULL;
    }
    else{
        gScreenInfo->prev_screen_type  = NULL;
    }

    gScreenInfo->screen_title = ccl_strdup(screen_info->screen_name);
    if(screen_info->screen_type != NULL) {
        gScreenInfo->screen_type = ccl_strdup(screen_info->screen_type);
    }
    if(screen_info->screen_transition_type != NULL) {
        if(gScreenInfo->transition_type != NULL) {
            gPlatformIf->mem_free(gScreenInfo->transition_type);
        }
        gScreenInfo->transition_type = ccl_strdup(screen_info->screen_transition_type);
    }
    gScreenInfo->screen_id = gPlatformIf->generate_uuid();

    if(screen_info->load_start > 0) {
        if(screen_info->load_end > 0 ){
            gScreenInfo->load_start = screen_info->load_start;
            gScreenInfo->load_end = screen_info->load_end;
        }
    }else {
        gScreenInfo->load_start = 0;
        gScreenInfo->load_end = 0;
    }

    return CCL_SUCCESS;
}

cJSON* cat_create_tags_context()
{

    cJSON *context_data = NULL;
    cJSON *context = NULL;
    cJSON *tags_data = NULL;

    // set the application info
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    if(gCustomTags != NULL) {
        tags_data = cJSON_Duplicate(gCustomTags, 1);

        context_data = cJSON_CreateObject();
        cJSON_AddItemToObject(context_data, "data", tags_data);
        context = cJSON_CreateObject();
        cJSON_AddStringToObject(context, KEY_SC, CUSTOM_TAG_CONTEXT_SCHEMA);
        cJSON_AddItemToObject(context, KEY_DT, context_data);
    }
    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    return context;
}

cJSON* cat_create_screen_load_context()
{
    if (!gScreenInfo) {
        return NULL;
    }
    cJSON *context = NULL;
    cJSON *context_data = NULL;

    if(gScreenInfo->load_start > 0 && gScreenInfo->load_end > 0) {
        context_data = cJSON_CreateObject();
        cJSON_AddNumberToObject(context_data, "ls", gScreenInfo->load_start);
        cJSON_AddNumberToObject(context_data, "le", gScreenInfo->load_end);

        context = cJSON_CreateObject();
        cJSON_AddStringToObject(context, KEY_SC, SCREEN_LOAD_TIME_CONTEXT_SCHEMA);
        cJSON_AddItemToObject(context, KEY_DT, context_data);
    }

    return context;
}

cJSON* cat_create_ue_app_init() {

    char *event_attr_str;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_init ++");

    cJSON *event_attr = cJSON_CreateObject();

    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    cJSON_AddStringToObject(event_attr, KEY_APP_NAME, gAppId);
    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }
    event_attr_str = cJSON_PrintUnformatted(event_attr);
    cJSON_Delete(event_attr);

    cJSON *raw_data = cJSON_CreateObject();
    cJSON_AddStringToObject(raw_data, KEY_NAME, APP_INIT_EVENT_NAME);
    cJSON_AddStringToObject(raw_data, KEY_CUSTOM_DATA,event_attr_str);
    if (event_attr_str != NULL)  gPlatformIf->mem_free(event_attr_str);

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, RAW_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, raw_data);

    cJSON *app_init_event = cJSON_CreateObject();
    cJSON_AddStringToObject(app_init_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(app_init_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_init --");

    return app_init_event;
}
cJSON* cat_create_context_info() {

    cJSON *screen_context = NULL;
    cJSON *clid_context = NULL;
    cJSON *metadata_context = NULL;

    cJSON *application_context = NULL;
    cJSON *app_load_context = NULL;
    cJSON *tags_context = NULL;
    cJSON *screen_load_context = NULL;


    ccl_console_log(CCL_LOG_LEVEL_INFO, "eh: cat_create_context_info ++");
    // clid context
    clid_context = cat_create_clid_context();
    // metadata context
    metadata_context = cat_create_metadata_context();
    // screen context
    screen_context = cat_create_screen_context();
    // application context
    application_context = cat_create_application_context();
    // app load time context
    app_load_context = cat_create_app_load_context();
    // custom tag context
    tags_context = cat_create_tags_context();
    // screen load time context
    screen_load_context = cat_create_screen_load_context();

    cJSON *aCo = cJSON_CreateArray();
    // add the contexts to array
    if(clid_context) {
        cJSON_AddItemToArray(aCo, clid_context);
    }
    if(metadata_context) {
        cJSON_AddItemToArray(aCo, metadata_context);
    }
    if(screen_context) {
        cJSON_AddItemToArray(aCo, screen_context);
    }
    if(application_context) {
        cJSON_AddItemToArray(aCo, application_context);
    }
    if(app_load_context) {
        cJSON_AddItemToArray(aCo, app_load_context);
    }
    if(tags_context) {
        cJSON_AddItemToArray(aCo, tags_context);
    }
    if(screen_load_context) {
        cJSON_AddItemToArray(aCo, screen_load_context);
    }

    cJSON *app_context_info = cJSON_CreateObject();
    cJSON_AddStringToObject(app_context_info, KEY_SC, APP_CONTEXTS_SCHEMA);
    cJSON_AddItemToObject(app_context_info, KEY_DT, aCo);

    ccl_console_log(CCL_LOG_LEVEL_INFO, "eh: cat_create_context_info --");
    return app_context_info;
}
cJSON* cat_create_event_info() {

    ccl_console_log(CCL_LOG_LEVEL_INFO, "eh: cat_create_event_info ++");

    cJSON *app_event_data = cJSON_CreateObject();

    // payload data
    cJSON_AddStringToObject(app_event_data, KEY_TRACKER_VERSION, CCL_VERSION);
    cJSON_AddStringToObject(app_event_data, KEY_EVENT_TYPE, EVENT_TYPE_VALUE);

    ccl_device_type_t device_type = gProtocol->platform_metadata->device_type;

    /* TODO: Keep the device platform once, as it is not going to change, also clid context */
    switch(device_type) {
        case CCL_DEVICE_TYPE_CONSOLE:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "cnsl");
            break;
        case CCL_DEVICE_TYPE_DESKTOP:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "pc");
            break;
        case CCL_DEVICE_TYPE_MOBILE:
        case CCL_DEVICE_TYPE_TABLET:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "mob");
            break;
        case CCL_DEVICE_TYPE_SETTOP:
        case CCL_DEVICE_TYPE_SMARTTV:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "tv");
            break;
        case CCL_DEVICE_TYPE_UNKNOWN:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "app");// not recommended to set as unknown DeviceType
            break;
        default:
            cJSON_AddStringToObject(app_event_data, KEY_PLATFORM, "app");
            break;
    }
    
    if (gGlobalVarLock && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(gGlobalVarLock);
    }
    cJSON_AddStringToObject(app_event_data, KEY_APP_ID, gAppId);

    if (gGlobalVarLock && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(gGlobalVarLock);
    }

    char *eid = gPlatformIf->generate_uuid();
    cJSON_AddStringToObject(app_event_data, KEY_EVENT_ID, eid);
    if(eid != NULL) gPlatformIf->mem_free(eid);

    cJSON_AddStringToObject(app_event_data, KEY_TNA, TNA_VALUE);

    if (gUserId != NULL){
        cJSON_AddStringToObject(app_event_data, KEY_UID, gUserId);
    }
    char *temp_value = gPlatformIf->mem_alloc(CAT_MAX_IID_LENGTH);
    if(temp_value == NULL){
        cJSON_Delete(app_event_data);
        return NULL;
    }
    memset(temp_value,0,CAT_MAX_IID_LENGTH);
    sprintf(temp_value,"%" PRIu64 ,gPlatformIf->epoch_time_ms());
    cJSON_AddStringToObject(app_event_data, KEY_STM, temp_value);
    if(temp_value != NULL) gPlatformIf->mem_free(temp_value);

    cJSON *context_info = cat_create_context_info();
    if (context_info == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_event_info - context info is null - ignoring further process");
        cJSON_Delete(app_event_data);
        return NULL;
    }

    char *context_str = cJSON_PrintUnformatted(context_info);
    cJSON_Delete(context_info);
    cJSON_AddStringToObject(app_event_data, KEY_CONTEXT,context_str);
    if(context_str != NULL) gPlatformIf->mem_free(context_str);

    ccl_console_log(CCL_LOG_LEVEL_INFO, "eh: cat_create_event_info --");
    return app_event_data;
}

cJSON* cat_create_ue_phb() {

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, PERIODIC_HB_SCHEMA);

    cJSON *empty_data = cJSON_CreateObject();
    cJSON_AddItemToObject(event_data, KEY_DT, empty_data);

    cJSON *phb_event = cJSON_CreateObject();
    cJSON_AddStringToObject(phb_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(phb_event, KEY_DT, event_data);

    return phb_event;
}

cJSON* cat_create_ue_custom_event(void *event_arg) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_custom_event ++");

    cat_custom_event_info_t *input_info = (cat_custom_event_info_t*)event_arg;
    if(input_info == NULL) {
        return NULL;
    }

    cJSON *raw_data = cJSON_CreateObject();
    cJSON_AddStringToObject(raw_data, KEY_NAME, input_info->name);
    if(input_info->name != NULL) gPlatformIf->mem_free(input_info->name);

    /* custom event data*/
    char *event_attr_str = cJSON_PrintUnformatted(input_info->data);
    cJSON_Delete(input_info->data);
    cJSON_AddStringToObject(raw_data, KEY_CUSTOM_DATA,event_attr_str);
    if (event_attr_str != NULL)  gPlatformIf->mem_free(event_attr_str);

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, RAW_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, raw_data);

    cJSON *custom_event = cJSON_CreateObject();
    cJSON_AddStringToObject(custom_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(custom_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_custom_event --");

    return custom_event;
}

cJSON* cat_create_ue_screen_view_event() {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_screen_view_event ++");

    if(gScreenInfo == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_ue_screen_view_event - gScreenInfo not set - ignoring further");
        return NULL;
    }

    cJSON *screen_view_data = cJSON_CreateObject();

    if (gScreenInfo->screen_title && gScreenInfo->screen_title[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_TITLE, gScreenInfo->screen_title);
    if (gScreenInfo->screen_id && gScreenInfo->screen_id[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_ID, gScreenInfo->screen_id);
    if (gScreenInfo->screen_type && gScreenInfo->screen_type[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_TYPE, gScreenInfo->screen_type);
    if (gScreenInfo->prev_screen_title && gScreenInfo->prev_screen_title[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_previousName, gScreenInfo->prev_screen_title);
    if (gScreenInfo->prev_screen_id && gScreenInfo->prev_screen_id[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_previousId, gScreenInfo->prev_screen_id);
    if (gScreenInfo->prev_screen_type && gScreenInfo->prev_screen_type[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_previousType, gScreenInfo->prev_screen_type);
    if (gScreenInfo->transition_type && gScreenInfo->transition_type[0])
        cJSON_AddStringToObject(screen_view_data, KEY_SCREEN_VIEW_transitionType, gScreenInfo->transition_type);

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, SCREEN_VIEW_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, screen_view_data);

    cJSON *screen_event = cJSON_CreateObject();
    cJSON_AddStringToObject(screen_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(screen_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_screen_view_event --");

    return screen_event;
}

cJSON* cat_create_ue_network_request_event(void *event_arg) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_network_request_event ++");

    cat_network_request_info_t *input_info = (cat_network_request_info_t*)event_arg;

    if(input_info == NULL) {
        return NULL;
    }

    /* network request event data*/
    cJSON *nw_req_data = cJSON_CreateObject();
    cJSON_AddStringToObject(nw_req_data, KEY_NW_REQ_URL,input_info->target_url); //static memory , no need to free
    cJSON_AddStringToObject(nw_req_data, KEY_NW_REQ_METHOD,input_info->method); // static memory , no need to free

    cJSON_AddNumberToObject(nw_req_data, KEY_NW_REQ_RESP_CODE,input_info->response_code);

    int duration = input_info->response_timestamp - input_info->request_timestamp;
    if(duration < 0) {
        duration = 0;
    }

    cJSON_AddNumberToObject(nw_req_data, KEY_NW_REQ_DURATION, duration);

    /* raw event */
    cJSON *event_data =cJSON_CreateObject();

    cJSON_AddStringToObject(event_data, KEY_SC, NW_REQUEST_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, nw_req_data);

    /* unstructured event */
    cJSON *nw_req_event = cJSON_CreateObject();
    cJSON_AddStringToObject(nw_req_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(nw_req_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_network_request_event --");

    return nw_req_event;
}

cJSON* cat_create_video_event(void *event_arg) {

    cat_custom_event_info_t *input_info = (cat_custom_event_info_t*)event_arg;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_video_event ++");

    if(input_info == NULL) {
        // Ideally this scenario wont happen, if log comes see the video 2 app dispatcher part.
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_video_event - input arg is null - ignoring further");
        return NULL;
    }

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, VIDEO_EVENTS_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, input_info->data);

    cJSON *video_event = cJSON_CreateObject();
    cJSON_AddStringToObject(video_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(video_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_video_event --");

    return video_event;
}

cJSON* cat_create_ue_app_install() {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_install ++");

    cJSON *event_data = cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, APP_INSTALL_EVENT_SCHEMA);

    cJSON *empty_data = cJSON_CreateObject();
    cJSON_AddItemToObject(event_data, KEY_DT, empty_data);

    cJSON *app_install_event = cJSON_CreateObject();
    cJSON_AddStringToObject(app_install_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(app_install_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_install --");

    return app_install_event;
}


cJSON* cat_create_ue_anr(void *event_arg) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_anr ++");

    cat_anr_info_t *input_info = (cat_anr_info_t*)event_arg;

    if(input_info == NULL) {
        return NULL;
    }

    /* anr event data*/
    cJSON *anr_data = cJSON_CreateObject();
    cJSON_AddNumberToObject(anr_data, KEY_ANR_START,input_info->anr_start);
    if(input_info->anr_reason != NULL && input_info->anr_reason[0] != 0) {
        cJSON_AddStringToObject(anr_data, KEY_ANR_REASON,input_info->anr_reason);
        gPlatformIf->mem_free(input_info->anr_reason);
    }

    /* raw event */
    cJSON *event_data =cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, ANR_START_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, anr_data);

    /* unstructured event */
    cJSON *anr_event = cJSON_CreateObject();
    cJSON_AddStringToObject(anr_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(anr_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_anr --");

    return anr_event;
}

cJSON* cat_create_ue_app_error(void *event_arg) {

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_error ++");

    cat_app_error_info_t *input_info = (cat_app_error_info_t*)event_arg;

    if(input_info == NULL) {
        return NULL;
    }

    /* application error event data*/
    cJSON *error_data = cJSON_CreateObject();

    const char *error_language = cat_util_get_language_string(input_info->error_lang);

    cJSON_AddStringToObject(error_data, "programmingLanguage", error_language); // no need to free this memory, as it is a static string
    cJSON_AddStringToObject(error_data, "message", input_info->error_msg);
    gPlatformIf->mem_free(input_info->error_msg);

    if(input_info->line_number > 0) {
        cJSON_AddNumberToObject(error_data, "lineNumber", input_info->line_number);
    }
    if(input_info->thread_id > 0) {
        cJSON_AddNumberToObject(error_data, "threadId", input_info->thread_id);
    }
    if(input_info->line_column > 0) {
        cJSON_AddNumberToObject(error_data, "lineColumn", input_info->line_column);
    }
    if(input_info->is_fatal == 0) {
        cJSON_AddFalseToObject(error_data, "isFatal");
    } else if(input_info->is_fatal == 1) {
        cJSON_AddTrueToObject(error_data, "isFatal");
    }
    if(input_info->thread_name) {
        cJSON_AddStringToObject(error_data, "threadName", input_info->thread_name);
        gPlatformIf->mem_free(input_info->thread_name);
    }
    if(input_info->stack_trace) {
        cJSON_AddStringToObject(error_data, "stackTrace", input_info->stack_trace);
        gPlatformIf->mem_free(input_info->stack_trace);
    }
    if(input_info->cause_stack_trace) {
        cJSON_AddStringToObject(error_data, "causeStackTrace", input_info->cause_stack_trace);
        gPlatformIf->mem_free(input_info->cause_stack_trace);
    }
    if(input_info->class_name) {
        cJSON_AddStringToObject(error_data, "className", input_info->class_name);
        gPlatformIf->mem_free(input_info->class_name);
    }
    if(input_info->exception_name) {
        cJSON_AddStringToObject(error_data, "exceptionName", input_info->exception_name);
        gPlatformIf->mem_free(input_info->exception_name);
    }
    if(input_info->file_name) {
        cJSON_AddStringToObject(error_data, "fileName", input_info->file_name);
        gPlatformIf->mem_free(input_info->file_name);
    }

    /* raw event */
    cJSON *event_data =cJSON_CreateObject();
    cJSON_AddStringToObject(event_data, KEY_SC, APPLICATION_ERROR_EVENT_SCHEMA);
    cJSON_AddItemToObject(event_data, KEY_DT, error_data);

    /* unstructured event */
    cJSON *error_event = cJSON_CreateObject();
    cJSON_AddStringToObject(error_event, KEY_SC, UE_EVENT_SCHEMA);
    cJSON_AddItemToObject(error_event, KEY_DT, event_data);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_ue_app_error --");

    return error_event;
}

char* cat_create_event_payload(void* event_info) {

    cat_event_info_t *input_info;
    input_info = (cat_event_info_t*)event_info;

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_event_payload ++");
    
    if (input_info->evt_type == CAT_EXT_EVT_SCREEN_VIEW) {
        if(!input_info->evt_data) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_event_payload - screen_view - event_data is null");
            return NULL;
        }
        cat_screen_info_t *screen_input_info = (cat_screen_info_t*) input_info->evt_data; // this gets freed in the caller function, donot free this
        if(CCL_SUCCESS != cat_update_screen_view_context(screen_input_info)) {
            gPlatformIf->mem_free(screen_input_info->screen_name);
            screen_input_info->screen_name = NULL;
            if(screen_input_info->screen_type)  {
                gPlatformIf->mem_free(screen_input_info->screen_type);
                screen_input_info->screen_type = NULL;
            }
            if (screen_input_info->screen_transition_type){
                gPlatformIf->mem_free( screen_input_info->screen_transition_type);
                screen_input_info->screen_transition_type = NULL;
            }
            return NULL;
        }
        if (screen_input_info->screen_name){
            gPlatformIf->mem_free(screen_input_info->screen_name);
            screen_input_info->screen_name = NULL;
        }
        if (screen_input_info->screen_type){
            gPlatformIf->mem_free( screen_input_info->screen_type);
            screen_input_info->screen_type = NULL;
        }
        if (screen_input_info->screen_transition_type){
            gPlatformIf->mem_free( screen_input_info->screen_transition_type);
            screen_input_info->screen_transition_type = NULL;
        }
    }

    // form the common payload data fields and contexts
    cJSON *app_event_data = cat_create_event_info();
    if (app_event_data == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_event_payload - cat_create_event_info failed");
        return NULL;
    }

    cJSON *app_ue_event = NULL;
    switch(input_info->evt_type) {

        // Internal Triggered Events
        case CAT_INT_EVT_APP_INIT:
            app_ue_event = cat_create_ue_app_init();
            break;
        case CAT_INT_EVT_PHB:
            app_ue_event = cat_create_ue_phb();
            break;
        case CAT_INT_EVT_VIDEO_TO_APP:
            app_ue_event = cat_create_video_event(input_info->evt_data);
            break;

        // External Events - application triggered events.
        case CAT_EXT_EVT_APP_INSTALL:
            app_ue_event = cat_create_ue_app_install();
            break;
        case CAT_EXT_EVT_CUSTOM:
            app_ue_event = cat_create_ue_custom_event(input_info->evt_data);
            break;
        case CAT_EXT_EVT_SCREEN_VIEW:
            app_ue_event = cat_create_ue_screen_view_event();
            break;
        case CAT_EXT_EVT_NW_REQ:
            app_ue_event = cat_create_ue_network_request_event(input_info->evt_data);
            break;
        case CAT_EXT_EVT_ANR:
            app_ue_event = cat_create_ue_anr(input_info->evt_data);
            break;
        case CAT_EXT_EVT_APP_ERROR:
            app_ue_event = cat_create_ue_app_error(input_info->evt_data);
            break;
        default:
            // This will not execute, if comes, check the event dispatcher
            ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:cat_create_event_payload - invalid event");
    }
    // Add the event to event_data
    if(app_ue_event == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR,"eh:cat_create_event_payload - ue event is null - ignoring further process");
        cJSON_Delete(app_event_data);
        return NULL;
    }

    char *app_ue_event_str = cJSON_PrintUnformatted(app_ue_event);
    cJSON_Delete(app_ue_event);

    cJSON_AddStringToObject(app_event_data, KEY_UE_PR, app_ue_event_str);
    if (app_ue_event_str != NULL) gPlatformIf->mem_free(app_ue_event_str);

    // event occure time
    char *temp = gPlatformIf->mem_alloc(CAT_MAX_IID_LENGTH);
    if(temp == NULL){
        cJSON_Delete(app_event_data);
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "eh: cat_create_event_payload - mem alloc failed :%d",__LINE__);
        return NULL;
    }
    memset(temp,0,CAT_MAX_IID_LENGTH);
    sprintf(temp,"%" PRIu64, input_info->evt_occur_time);
    cJSON_AddStringToObject(app_event_data, KEY_DTM, temp);
    if (temp != NULL) gPlatformIf->mem_free(temp);

    cJSON *aPayload = cJSON_CreateArray();
    cJSON_AddItemToArray(aPayload,app_event_data);

    cJSON *app_event_request = cJSON_CreateObject();
    // payload schema
    cJSON_AddStringToObject(app_event_request, KEY_SC, PAYLOAD_SCHEMA);

    cJSON_AddItemToObject(app_event_request, KEY_DT, aPayload);

    char *event_json = cJSON_PrintUnformatted(app_event_request);
    cJSON_Delete(app_event_request);

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "eh: cat_create_event_payload --");

    return event_json;
}
