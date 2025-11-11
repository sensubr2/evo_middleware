//
// Copyright (c) 2014 Conviva. All rights reserved.
//

/// @file app_tracker.h
/// @author Shan <mshan@conviva.com>
/// @date Aug 2024


/// @defgroup app_tracker app_tracker
/// @{
/// @brief Top-level module for the Conviva App Tracker.
///
/// The application should call 

#ifndef APPTRACKER_H
#define APPTRACKER_H

#include "ccl_dictionary.h"

#define CAT_MAX_APP_NAME_LENGTH 64
#define CAT_MAX_USER_ID_LENGTH 64
#define CAT_MAX_IID_LENGTH 64

#define CCL_APP_MAX_SCREEN_NAME_LEN 1024
#define CCL_APP_MAX_SCREEN_ID_LEN 38

// Network Reequest Info Constants 
#define CAT_MAX_URL_LENGTH          1024
#define CAT_MAX_METHOD_LENGTH       15
#define CAT_MAX_BODY_LENGTH         10000 // 10 KB

#define CAT_MEMORY_ERROR -1
#define CAT_MUTEX_ERROR  -2
#define CAT_INPUT_ERROR  -3
#define CAT_TIMER_ERROR  -4
#define CAT_ERROR   0
#define CAT_SUCCESS 1

#define CAT_MAX_APP_BUILD_LENGTH    64
#define CAT_MAX_APP_VERSION_LENGTH  64


/// Use to set the network request details
typedef struct cat_network_request_info {
    /** mandatory fields */
    /** network url */
    char target_url[CAT_MAX_URL_LENGTH];
    /** request method of the network request */
    char method[CAT_MAX_METHOD_LENGTH];
    /** reponse code of the request */
    int response_code;
    /** timestamp in which request is made  in ms*/
    uint64_t request_timestamp;
    /** timestamp in which response obtained in ms */
    uint64_t response_timestamp;

    /** Optional Fields */
    /** request header params */
    void *request_header;
    /** response header params */
    void *response_header;
    /** request body params */
    void *request_body;
    /** response body params */
    void *response_body;
}cat_network_request_info_t;

/// Application Not Responding details
typedef struct cat_anr_info {
    /** anr start time in ms - mandatory*/
    uint64_t anr_start;
    /** reason for anr  - Optional*/
    char *anr_reason;
}cat_anr_info_t;

/// Use to set the application details
typedef struct cat_app_info {
    /** Mandatory Fields */
    /** network url */
    char app_build[CAT_MAX_APP_BUILD_LENGTH];
    /** request method of the network request */
    char app_version[CAT_MAX_APP_VERSION_LENGTH];

    /** Optional Fields */
    /** timestamp in which app load start in ms*/
    uint64_t app_load_start;
    /** timestamp in which app load end in ms*/
    uint64_t app_load_end;
}cat_app_info_t;


/// Language of the error message
typedef enum cat_error_lang {
    CAT_ERROR_LANG_UNKNOWN = 0, // Unknown language
    CAT_ERROR_LANG_JAVA,
    CAT_ERROR_LANG_SCALA,
    CAT_ERROR_LANG_KOTLIN,
    CAT_ERROR_LANG_GROOVY,
    CAT_ERROR_LANG_RUBY,
    CAT_ERROR_LANG_GOLANG,
    CAT_ERROR_LANG_JAVASCRIPT,
    CAT_ERROR_LANG_PHP,
    CAT_ERROR_LANG_PYTHON,
    CAT_ERROR_LANG_OBJECTIVEC,
    CAT_ERROR_LANG_SWIFT,
    CAT_ERROR_LANG_C,
    CAT_ERROR_LANG_CPLUSPLUS,
    CAT_ERROR_LANG_CSHARP,
    CAT_ERROR_LANG_ACTIONSCRIPT,
    CAT_ERROR_LANG_LUA,
    CAT_ERROR_LANG_RUST,
    CAT_ERROR_LANG_HASKELL,
    CAT_ERROR_LANG_CLOJURE,
    CAT_ERROR_LANG_ERLANG,
    CAT_ERROR_LANG_ELIXIR,
    CAT_ERROR_LANG_CRYSTAL,
    CAT_ERROR_LANG_PONY,
    CAT_ERROR_LANG_NIM
}cat_error_lang_t;

#define  STR_MAX_LEN_1024       1024
#define  STR_MAX_LEN_2048       2048
#define  STR_MAX_LEN_8192       8192

/// Application Error Information
typedef struct cat_app_error_info {
    /** Mandatory Fields */
    /** language of the error message */
    cat_error_lang_t error_lang;
    /** error message  - 2K is max length */
    char *error_msg;

    /** Optional Fields */
    /** thread name - 1K is max length */
    char *thread_name;
    /** thread id*/
    int thread_id;
    /** stack trace - 8K is max length */
    char *stack_trace;
    /** cause stack trace - 8K is max length */
    char *cause_stack_trace;
    /** line number*/
    int line_number;
    /** line column number*/
    int line_column;
    /** class name - 1K is max length */
    char *class_name;
    /** exception name - 1K is max length */
    char *exception_name;
    /** file name - 1K is max length */
    char *file_name;
    /** fatal  - 0 for non fatal and 1 for fatal*/
    int is_fatal;
}cat_app_error_info_t;


/// Screen details
typedef struct cat_screen_info {
    /** Mandatory Fields */
    /** Name of screen */
    char *screen_name;

    /** Optional Fileds */
    /** Type of screen  */
    char *screen_type;
    /** screen transition type */
    char *screen_transition_type;
    /** screen load start time in ms*/
    uint64_t load_start;
    /** screen load end time in ms*/
    uint64_t load_end;
}cat_screen_info_t;


/// @brief Sets the user ID for ECO
/// @param uid user_id value
/// @return CAT_SUCCESS / CAT_ERROR
int cat_set_user_id(const char* uid);

/// @brief send custom event to eco
/// @param name name of the event
/// @param attributes attributes for the event, can be empty dictionary
/// @return CAT_SUCCESS / CAT_ERROR
int cat_send_custom_event(const char *name, ccl_dictionary_t *attributes);

/// @brief send the screen info 
/// @param screen_info details of the screen like name, type, load times.
/// @return CAT_SUCCESS / CAT_ERROR
int cat_track_screen_view(cat_screen_info_t *screen_info);

/// @brief send the network request info to eco
/// @param nw_info network info parameters, memory has to be allocated and freed for nw_info.
/// @return CAT_SUCCESS / CAT_ERROR
int cat_track_network_request(cat_network_request_info_t *nw_info);

/// @brief pause the app tracker to stop monitoring
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_pause_tracker(void);

/// @brief resume the app tracker to start monitoring again
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_resume_tracker(void);

/// @brief notifies the app install event, normally calls on fresh launch after install or upgrade
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_track_app_install(void);

/// @brief set application info, can set right after the tracker creation.
/// @param app_info application info parameters like buil, version and loading timing details.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_set_application_info(cat_app_info_t *app_info);

/// @brief send the ANR(application not responding) event, shall send on unrecovered ANRs on next launch.
/// @param anr_info , anr info inlcudes time of ANRs start and reason.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_track_anr(cat_anr_info_t *anr_info);


/// @brief send the application error to eco, use this API for realtime error tracking.
/// @param error_info , error info inlcudes message, exception, class, function details.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_track_application_error(cat_app_error_info_t *error_info);

/// @brief set the custom tags
/// @param tags , tags key-value pairs.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_set_custom_tags(ccl_dictionary_t *tags);

/// @brief clear the specific custom tags with keys
/// @param keys , keys to be deleted from tags.
/// @param key_count , number of input keys.
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_clear_custom_tags(char *keys[], int key_count);

/// @brief clear all custom tags
/// @return
/// - CCL_SUCCESS
/// - CCL_ERROR
int cat_clear_all_custom_tags();



#endif /* APPTRACKER_H*/

/// @}
