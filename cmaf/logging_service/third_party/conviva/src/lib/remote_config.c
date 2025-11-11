#include "remote_config.h"
#include "dictionary.h"


extern ccl_platform_t *gPlatformIf;
cat_remote_config_t* gRemoteConfig = NULL;
uint64_t gRcLastEpoch = 0;
char* gJsonRemoteConfig = NULL;
extern void cat_reset_rc_fetch_timer(int new_interval_mn);
extern void cat_reset_phb_timer(int enable, int new_interval_s, int delay_s);

void parse_tracker_configuration(ccl_dictionary_t *cfg_bundle, cat_remote_config_t* curr_conf) {

    void *sval = NULL;

    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_APP_CTX);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - applicationContext:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.application_context = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - applicationContext is not available");
    }
    
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_SCREEN_CTX);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - screenContext:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.screen_context = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - screenContext is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_PLATFORM_CTX);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - platformContext:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.platform_context = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - platformContext is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_DEEPLINK_CTX);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - deepLinkContext:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.deep_link_context = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - deepLinkContext is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_SCREEN_VIEW);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - screenViewAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.screen_view_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - screenViewAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_LIFECYCLE);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - lifecycleAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.lifecycle_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - lifecycleAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_INSTALL);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - installAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.install_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - installAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_EXCEPTION);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - exceptionAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.exception_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - exceptionAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_CLICK);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - userClickAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.user_click_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - userClickAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_PERIODIC_HEARTBEAT);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - enablePeriodicHeartbeat:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.enable_periodic_heartbeat = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - enablePeriodicHeartbeat is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_ANR);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - anrTracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.anr_tracking = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - anrTracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_DEEPLINK);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - deepLinkAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.deep_link_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - deepLinkAutotracking is not available");
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_PH_INTERVAL);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - periodicHeartbeatInterval:%d",CCL_POINTER_TO_NUMBER(sval));
        int interval = CCL_POINTER_TO_NUMBER(sval);
        if(interval <= 0) {
            curr_conf->tracker_config.periodic_heartbeat_interval = CAT_DEFAULT_PHB_INTERVAL_S;
        } else {
            curr_conf->tracker_config.periodic_heartbeat_interval = interval;
        }
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - periodicHeartbeatInterval is not available");
        curr_conf->tracker_config.periodic_heartbeat_interval = CAT_DEFAULT_PHB_INTERVAL_S;
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_PH_DELAY);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - periodicHeartbeatDelay:%d",CCL_POINTER_TO_NUMBER(sval));
        int delay = CCL_POINTER_TO_NUMBER(sval);
        if(delay <= 0) {
            curr_conf->tracker_config.periodic_heartbeat_delay = CAT_DEFAULT_PHB_DELAY_S;
        } else {
            curr_conf->tracker_config.periodic_heartbeat_delay = delay;
        }
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - periodicHeartbeatDelay is not available");
        curr_conf->tracker_config.periodic_heartbeat_delay = CAT_DEFAULT_PHB_DELAY_S;
    }
    sval = ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_DIAGNOSTIC);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_tracker_configuration - diagnosticAutotracking:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->tracker_config.diagnostic_enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_tracker_configuration - diagnosticAutotracking is not available");
    }
    // reset the periodic heartbeat timer
    int enable = curr_conf->tracker_config.enable_periodic_heartbeat;
    int interval = curr_conf->tracker_config.periodic_heartbeat_interval;
    int delay = curr_conf->tracker_config.periodic_heartbeat_delay;

    cat_reset_phb_timer(enable, interval, delay);

}

void parse_network_configuration(ccl_dictionary_t *nw_config, cat_remote_config_t* curr_conf){

    void *sval = NULL;

    sval = ccl_dictionary_tget(nw_config, CAT_RC_KEY_NW_ENDPOINT);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_network_configuration - endpoint:%s",(char*)sval);
        if(curr_conf->nw_config.endpoint != NULL) {
            gPlatformIf->mem_free(curr_conf->nw_config.endpoint);
        }
        curr_conf->nw_config.endpoint = ccl_strdup((char*)sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_network_configuration - endpoint is not available");
    }

    sval = ccl_dictionary_tget(nw_config, CAT_RC_KEY_NW_MEND);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_network_configuration - mend:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->nw_config.merge_endpoint = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_network_configuration - mend is not available");
    }

    sval = ccl_dictionary_tget(nw_config, CAT_RC_KEY_NW_ENC);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_network_configuration - encoding:%s",(char*)sval);
        if(curr_conf->nw_config.encoding != NULL) {
            gPlatformIf->mem_free(curr_conf->nw_config.encoding);
        }
        curr_conf->nw_config.encoding = ccl_strdup((char*)sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_network_configuration - encoding is not available");
    }
}

void parse_custom_event_configuration(ccl_dictionary_t *ce_config, cat_remote_config_t* curr_conf) {

    char **block_list;

    /* blocklist configuration */
    block_list = (char **)ccl_dictionary_tget(ce_config, CAT_RC_KEY_BLOCKLIST);
    if (block_list != NULL) {
        // read the blocklist
        int i=0;
        // calculates the number of entries in array
        while(block_list[i] != NULL ) {
            ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_custom_event_configuration - block_list [%d]:%s",i, block_list[i]);
            i++;
        }
        if(i > 0 ){
            char **list = (char **) gPlatformIf->mem_alloc(sizeof(char *) * (i+1));
            if(list == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_custom_event_configuration - failed to create memory for blocklist");
                curr_conf->ce_config.blocklist_size = 0;
                return;
            }
            int block_list_size = i;
            i = 0;
            // Store the array elements
            while(i < block_list_size ) {
                list[i] = ccl_strdup(block_list[i]);
                i++;
            }
            list[i] = 0;

            // Update the new list
            curr_conf->ce_config.blocklist = list;
            curr_conf->ce_config.blocklist_size = block_list_size;
        } else {
            curr_conf->ce_config.blocklist_size = 0;
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_custom_event_configuration - block_list is not present");
    }
}
void parse_network_request_configuration(ccl_dictionary_t *nw_req_config, cat_remote_config_t* curr_conf) {

    void *sval = NULL;

    sval = ccl_dictionary_tget(nw_req_config, CAT_RC_KEY_ENABLED);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_network_request_configuration - enable:%d",CCL_POINTER_TO_NUMBER(sval));
        curr_conf->nw_req_config.enable = CCL_POINTER_TO_NUMBER(sval);
        sval = NULL;
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_network_request_configuration - enable is not available, proceeding with false");
        curr_conf->nw_req_config.enable = 0;
    }
    // Check if feature is disable or not
    if(!curr_conf->nw_req_config.enable) {
        //no further parsing required since feature is disabled.
        curr_conf->nw_req_config.blocklist_size = 0;
        curr_conf->nw_req_config.blocklist = NULL;
        return;
    }


    char **block_list;
    int block_list_size = 0;
    /* blocklist configuration */
    block_list = (char **)ccl_dictionary_tget(nw_req_config, CAT_RC_KEY_BLOCKLIST);
    if (block_list != NULL) {
        // read the blocklist
        int i=0;
        // calculates the number of entries in array
        while(block_list[i] != NULL ) {
            ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_network_request_configuration - block_list [%d]:%s",i, block_list[i]);
            i++;
        }
        if(i > 0 ){
            char **list = (char **) gPlatformIf->mem_alloc(sizeof(char *) * (i+1));
            if(list == NULL) {
                ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: parse_network_request_configuration - failed to create memory for blocklist");
                curr_conf->nw_req_config.blocklist_size = 0;
                return;
            }
            block_list_size = i;
            i = 0;
            // Store the array elements
            while(i < block_list_size ) {
                list[i] = ccl_strdup(block_list[i]);
                i++;
            }
            list[i] = 0;
            
            // Update the blocklist
            curr_conf->nw_req_config.blocklist = list;
            curr_conf->nw_req_config.blocklist_size = block_list_size;
        } else {
            curr_conf->nw_req_config.blocklist_size = 0;
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_network_request_configuration - block_list is not present");
        curr_conf->nw_req_config.blocklist_size = 0;
    }

    // TODO collect attribute parsing
    // coll_attr = (char **)ccl_dictionary_tget(nw_req_config, CAT_RC_KEY_NWT_COLLECTATTR);
    // if(coll_attr) {
    //     parse_nw_req_conf_collect_attribute(coll_attr, curr_config);
    // } else {
    //     debug!("rc:: parse_network_request_configuration - collectattr is not present");
    // }  
}

int parse_bundle_configuration(ccl_dictionary_t **cfg_bundle_array, cat_remote_config_t* curr_conf){
      
    ccl_dictionary_t *tracker_conf = NULL;
    ccl_dictionary_t *nw_conf = NULL, *ce_conf = NULL;
    ccl_dictionary_t *nw_req_conf = NULL;
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_bundle_configuration ++");
    
    if(!cfg_bundle_array) {
        return CAT_ERROR;
    }

    // FUTURE reading the first array directly, change this if RC format changes
    ccl_dictionary_t *cfg_bundle = cfg_bundle_array[0];

    // already namespace check is done in rc_check, so no check required just add it

    /* tracker configuration */
    tracker_conf = (ccl_dictionary_t *) ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_TRACKER_CONF);
    if (tracker_conf != NULL) {
        // parse the tracker configuration
        parse_tracker_configuration(tracker_conf, curr_conf);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_bundle_configuration - trackerConfiguration is not present");
    }

    /* network configuration */
    nw_conf = (ccl_dictionary_t *) ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_NW_CONFIG);
    if (nw_conf != NULL) {
        // parse the network configuration
        parse_network_configuration(nw_conf, curr_conf);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_bundle_configuration - networkConfiguration is not present");
    }

    // /* custom event tracking configuration */
    ce_conf = (ccl_dictionary_t *) ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_EVENT_CONFIG);
    if (ce_conf != NULL) {
        // parse the custom event configuration
        parse_custom_event_configuration(ce_conf, curr_conf);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_bundle_configuration - customEventTrackingConfiguration is not present");
        curr_conf->ce_config.blocklist_size = 0;
    }

    /* network request tracking configuration */
    nw_req_conf = (ccl_dictionary_t *) ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_NW_TRACK_CONFIG);
    if (nw_req_conf != NULL) {
        // parse the network request configuration
        parse_network_request_configuration(nw_req_conf, curr_conf);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: parse_bundle_configuration - networkRequestTrackingConfiguration is not present");
        curr_conf->nw_req_config.blocklist_size = 0;
        // TODO update the collect attr.
    }
    
    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "rc: parse_bundle_configuration --");
    return CAT_SUCCESS;
}

int cat_check_rc_update(char* new_conf, int cur_version) {
    void *pval;
    ccl_dictionary_t *tbl;
    int version = 0;

    if (new_conf == NULL || *new_conf == 0 ) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - empty remote config");
        return CAT_ERROR;
    }

    tbl = ccl_dictionary_from_json(new_conf);

    if (!tbl) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - can not parse the remote config: %s", new_conf);
        return CAT_ERROR;
    }

    /* extract version */
    pval = ccl_dictionary_tget(tbl, CAT_RC_KEY_CFG_VERSION);
    if (pval != NULL) {
        version = (int) CCL_POINTER_TO_NUMBER(pval);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - version is not present");
        ccl_dictionary_destroy(tbl);
        return CAT_ERROR;
    }
    if (version == cur_version) {
        // version change
        ccl_dictionary_destroy(tbl);
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - same version: %d", version);
        return CAT_ERROR;
    }

    // CAT check
    ccl_dictionary_t **cfg_bundle_array = (ccl_dictionary_t **) ccl_dictionary_tget(tbl, CAT_RC_KEY_CFG_BUNDLE);
    if (cfg_bundle_array == NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - configurationBundle is not present");
        ccl_dictionary_destroy(tbl);
        return CAT_ERROR;
    }

    ccl_dictionary_t *cfg_bundle = cfg_bundle_array[0];
    char *sval = (char *) ccl_dictionary_tget(cfg_bundle, CAT_RC_KEY_NAMESPACE);
    if (sval != NULL) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - namespace: %s",sval);
        if (strcmp(sval,CAT_RC_VAL_NAMESPACE) != 0) {
            /* namespace not matches */
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - namespace not matches");
            ccl_dictionary_destroy(tbl);
            return CAT_ERROR;
        }
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_check_rc_update - namespace not found");
        ccl_dictionary_destroy(tbl);
        return CAT_ERROR;
    }

    ccl_dictionary_destroy(tbl);
    return CAT_SUCCESS;
}

int cat_parse_remote_config(ccl_dictionary_t* new_conf, cat_remote_config_t *curr_conf) {

    void *pval;
    ccl_dictionary_t *tbl, **cfg_bundle;
    int cri = 0;
    int ret = CAT_ERROR;

    if (new_conf == NULL ) {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - empty remote config");
        return ret;
    }

    tbl = new_conf;

    /* extract version */
    pval = ccl_dictionary_tget(tbl, CAT_RC_KEY_CFG_VERSION);
    if (pval != NULL) {
        int version = (int) CCL_POINTER_TO_NUMBER(pval);
        curr_conf->rc_version = version;
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - version :%d",version);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - version is not present - this log should not come");
    }

    /* extract cri */
    pval = ccl_dictionary_tget(tbl, CAT_RC_KEY_CRI);
    if (pval != NULL) {
        cri = (int) CCL_POINTER_TO_NUMBER(pval);
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - cri :%d",cri);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - cri is not present");
    }
    // checking min range of cri
    if (cri <= 0 ) {
        ccl_console_log(CCL_LOG_LEVEL_INFO, "rc: cat_parse_remote_config - invalid cri: %d , proceeding with default cri", cri);
        cri = CAT_DEFAULT_CRI_IN_MN;
    }

    /* configuration bundle array */
    cfg_bundle = (ccl_dictionary_t **) ccl_dictionary_tget(tbl, CAT_RC_KEY_CFG_BUNDLE);
    if (cfg_bundle != NULL) {
        // parse the configuration bundle
        ret = parse_bundle_configuration(cfg_bundle, curr_conf);
    } else {
        ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config - configurationBundle is not present");
    }
    ccl_console_log(CCL_LOG_LEVEL_ERROR, "rc: cat_parse_remote_config -- version:%d",curr_conf->rc_version);

    // reset the rc fetch timer interval
    cat_reset_rc_fetch_timer(cri);
    curr_conf->cri = cri;
    
    return ret;
}
