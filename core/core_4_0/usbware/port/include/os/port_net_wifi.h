/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_WIFI_NET_DEV_H_
#define _PORT_WIFI_NET_DEV_H_

#include <uw_host_wifi.h>

/*
 * Wireless extension callbacks:
 * First parameter is application context,
 * Other - are same as in driver API, see port/include/host/uw_host_wifi.h
 */

typedef struct {
    result_t (*uwh_wifi_set_phy_mode)(app_ctx_h app_ctx,
	uwh_wifi_phy_mode_t phy_mode, uint8_t ch_list_id);
    
    result_t (*uwh_wifi_update_assoc_info)(app_ctx_h app_ctx,
	uwh_wifi_bss_info_t *bss);

    result_t (*uwh_wifi_bssid_list_scan)(app_ctx_h app_ctx);

    result_t (*uwh_wifi_bssid_list_get_first)(app_ctx_h app_ctx,
	uwh_wifi_bss_info_t *bss);

    result_t (*uwh_wifi_bssid_list_get_next)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);

    result_t (*uwh_wifi_associate)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);

    result_t (*uwh_wifi_disassociate)(app_ctx_h app_ctx);

} uwh_wifi_extension_cb_t;

void net_scan_finished(netdev_h dev, result_t status);

#endif /*_PORT_WIFI_NET_DEV_H_*/
