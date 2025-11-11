#ifndef CCLSETTINGS_H
#define CCLSETTINGS_H

#include "ccl.h"
#include "util.h"

/* The next line will be modified by set_versions.pl */
#define CCL_VERSION                 "2.185.1.0"

#define CCL_APP_PLATFORM            "app"

#define CCL_DEFAULT_PLAYER_POLL_INTERVAL             (200) /* millisecond */
#define CCL_DEFAULT_HEARTBEAT_INTERVAL               (20 * 1000) /* millisecond */
#define CCL_DEFAULT_CWS_GATEWAY                      "cws.conviva.com"
#define CCL_DEFAULT_TESTONLY_GATEWAY                 "testonly.conviva.com"
#define CCL_DEFAULT_SCU_GATEWAY_URL                  "https://cws.conviva.com"  //Secured Gateway`
#define CCL_DEFAULT_NON_SCU_GATEWAY_URL              "http://cws.conviva.com"   //Non-Secured Gateway`
#define CCL_CUSTOMER_SPEC_GATEWAY_URL_PATTERN        "https://%s.%s"
#define CCL_CUSTOMER_SPEC_HINTED_GATEWAY_URL_PATTERN "https://%s.%s.%s"
#define CCL_DEFAULT_LOG_LEVEL                        CCL_LOG_LEVEL_WARN
#define CCL_DEFAULT_GATEWAY_PATH                     "0/wsg"

#define CCL_PLATFORM                                 "C"

#define CCL_PLATFORM_METADATA_SCHEMA                 "gen1"
#define CCL_PLATFORM_METADATA_SCHEMA_ECO             "sdk.c.eco.1"

/* a string assigned by Conviva to this particular physical device, up to 43 characters long */
#define CCL_MAX_CLIENT_ID_LENGTH                     48
/* a string assigned by Conviva, up to 40 characters long */
#define CCL_MAX_CUSTOMER_ID_LENGTH                   48

#define CCL_BUFSIZE                                  1024

#define DEFAULT_SIGNAL_STRENGTH                      1000

/** the global setting */
extern ccl_settings_t *gSettings;

/** the global IPv4 gateway URL */
extern char gIPv4_gateway_url[CCL_MAX_URL_LENGTH];

/** the global IPv6 gateway URL */
extern char gIPv6_gateway_url[CCL_MAX_URL_LENGTH];

/** the global client id */
extern char *gClientId;

/** the global customer key */
extern char *gCustomerKey;

/** the global player instance id */
extern int gPlayerInstanceId;

/** the global user Id */
extern char* gUserId;

/* the global App identifier */
extern char *gAppId;

typedef struct cat_screen_view_info {
    /**     Screen Title */
    char    *screen_title;
    /**     screen Id */
    char    *screen_id;
    /**     screen type */
    char    *screen_type;
    /**     Previous screen title */
    char    *prev_screen_title;
    /**     Previous screen id */
    char    *prev_screen_id;
    /**     Previous screen type */
    char    *prev_screen_type;
    char    *transition_type;
    uint64_t    load_start;
    uint64_t    load_end;
}cat_screen_view_info_t;

/* store the screen info */
extern cat_screen_view_info_t *gScreenInfo;
extern cat_app_info_t gAppInfo;

/**
 * Initializes the Settings
 * @param customer_key a costomer id
 * @param settings the client's settings
 * @return 0 on success, -1 on failure
 */
extern int ccl_settings_init(const char *customer_key, const ccl_settings_t *settings);

/**
 * Cleans up the Settings
 */
extern void ccl_settings_cleanup(void);

extern void ccl_save_data(void);

/** This function is used to create hinted global sessions */
extern void ccl_create_hinted_global_session(void);

extern int isValidClientId(const char *clientId);

#endif /* CCLSETTINGS_H */
