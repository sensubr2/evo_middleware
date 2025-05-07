/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_WIFI_NET_DEV_H_
#define _PORT_WIFI_NET_DEV_H_

#include <uw_host_wifi.h>

/* Net-Dev Wi-Fi Extension API */

/*
 * Wi-Fi Class Driver Callbacks
 * The first parameter of all callbacks (@app_ctx) holds the Wi-Fi Class
 * Driver's Net-Dev context.
 * The other parameters match those of the equivalent Wi-Fi Class Driver
 * functions (see include/port/host/uw_host_wifi.h).
 */
typedef struct {
    /* Set PHY mode callback */
    result_t (*uwh_wifi_set_phy_mode)(app_ctx_h app_ctx,
        uwh_wifi_phy_mode_t phy_mode, uint8_t ch_list_id);
    /* Get association information callback */
    result_t (*uwh_wifi_update_assoc_info)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);
    /* Start scan process callback */
    result_t (*uwh_wifi_bssid_list_scan)(app_ctx_h app_ctx);
    /* Get first available BSS information callback */
    result_t (*uwh_wifi_bssid_list_get_first)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);
    /* Get next available BSS information callback */
    result_t (*uwh_wifi_bssid_list_get_next)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);
    /* Start association callback */
    result_t (*uwh_wifi_associate)(app_ctx_h app_ctx,
        uwh_wifi_bss_info_t *bss);
    /* Disassociation callback */
    result_t (*uwh_wifi_disassociate)(app_ctx_h app_ctx);
} uwh_wifi_extension_cb_t;

/* Scan process completed notification function */
void net_scan_finished(netdev_h dev, result_t status);

#endif /*_PORT_WIFI_NET_DEV_H_*/
