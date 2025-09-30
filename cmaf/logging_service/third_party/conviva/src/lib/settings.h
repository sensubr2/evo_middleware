#ifndef CCLSETTINGS_H
#define CCLSETTINGS_H

#include "ccl.h"
#include "util.h"

/* The next line will be modified by set_versions.pl */
#define CCL_VERSION                 "2.176.0.0"

#define CCL_DEFAULT_PLAYER_POLL_INTERVAL        (200) /* millisecond */
#define CCL_DEFAULT_HEARTBEAT_INTERVAL          (20 * 1000) /* millisecond */
#define CCL_DEFAULT_CWS_GATEWAY                 "cws.conviva.com"
#define CCL_DEFAULT_SCU_GATEWAY_URL             "https://cws.conviva.com"  //Secured Gateway`
#define CCL_DEFAULT_NON_SCU_GATEWAY_URL         "http://cws.conviva.com"   //Non-Secured Gateway`
#define CCL_CUSTOMER_SPEC_GATEWAY_URL_PATTERN   "https://%s.%s"
#define CCL_DEFAULT_LOG_LEVEL                   CCL_LOG_LEVEL_WARN
#define CCL_DEFAULT_GATEWAY_PATH                "0/wsg"

#define CCL_PLATFORM                    "C"

#define CCL_PLATFORM_METADATA_SCHEMA    "gen1"

/* a string assigned by Conviva to this particular physical device, up to 43 characters long */
#define CCL_MAX_CLIENT_ID_LENGTH       48
/* a string assigned by Conviva, up to 40 characters long */
#define CCL_MAX_CUSTOMER_ID_LENGTH     48

#define CCL_BUFSIZE                    1024

#define DEFAULT_SIGNAL_STRENGTH        1000

/** the global setting */
extern ccl_settings_t *gSettings;

/** the global client id */
extern char *gClientId;

/** the global customer key */
extern char *gCustomerKey;

/** the global player instance id */
extern int gPlayerInstanceId;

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

extern void ccl_save_client_id(void);

#endif /* CCLSETTINGS_H */
