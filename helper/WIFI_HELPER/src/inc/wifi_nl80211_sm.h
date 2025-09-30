#ifndef _WIFI_CFG_SM_H_
#define _WIFI_CFG_SM_H_










enum cfg_connect_states
{
    STATE_CFG_NOT_ASSOCIATED,
    STATE_CFG_AUTHENTICATING,
    STATE_CFG_ASSOCIATING,
    STATE_CFG_ASSOCIATED,
    CFG_MAX_STATES
};

enum cfg_connect_events
{
    EVENT_CFG_ASSOCIATE,
    EVENT_CFG_DISASSOCIATE,
    EVENT_CFG_AUTHENTICATED,
    EVENT_CFG_DEAUTHENTICATED,
    EVENT_CFG_ASSOCIATED,
    EVENT_CFG_DISASSOCIATED,
    CFG_MAX_EVENTS
};


#if 0
void wifi_cfg_conn_add_event(enum cfg_connect_events event);
enum cfg_connect_events wifi_cfg_conn_get_new_event();
void wifi_cfg_conn_set_state(enum cfg_connect_states state);
void wifi_cfg_conn_sm_do_action();
#endif


extern void wifi_cfg_init_connect_sm(const XWifiIfName ifName);

#endif
/* end of file */
