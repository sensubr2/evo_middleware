/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>
#include "wifi_scan_app.h"

/*
 * This file is a hack to demonstrate how to select and connect to a wireless
 * network.
 * It is based on provisional APIs which WILL be changed in the near future.
 */
static app_ctx_h app_ctx;
static uwh_wifi_extension_cb_t wifi_cbs;

static uint8_t *str_auth_mode[5] = {
    (uint8_t *)"Not secured",
    (uint8_t *)"Secure WEP",
    (uint8_t *)"Secure WPA - PSK",
    (uint8_t *)"Secure WPA2 - PSK",
    (uint8_t *)"Secure Unknown" };

static result_t show_scan_results(void)
{
    result_t rc;
    uwh_wifi_bss_info_t bss;

    rc = wifi_cbs.uwh_wifi_bssid_list_get_first(app_ctx, &bss);
    if (rc)
    {
        jprintf("show_scan_results: Failed to get first network (%s)\n",
            uwe_str(rc));
        goto Exit;
    }

    jprintf("Found wireless networks:\n");
    jprintf("------------------------\n");

    while (!rc)
    {
        jprintf("mac: %02X:%02X:%02X:%02X:%02X:%02X, "
            "channel: %d, "
            "bit rate %02d mbps, "
            "ssid: \"%s\", "
            "is secured: %s\n",
            bss.bssid[0], bss.bssid[1], bss.bssid[2],
            bss.bssid[3], bss.bssid[4], bss.bssid[5],
            bss.channel,
            bss.rate_mbps / 1000000,
            (char *)bss.ssid,
            str_auth_mode[bss.auth_mode]);

        rc = wifi_cbs.uwh_wifi_bssid_list_get_next(app_ctx, &bss);
    }

    if (rc != UWE_NOENT)
    {
        jprintf("show_scan_results: Failed to get next network (%s)\n",
            uwe_str(rc));
        goto Exit;
    }

    jprintf("------------------------\n");

Exit:
    return rc;
}

static result_t select_network(void)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("select_network");

#ifdef CONFIG_JHOST_WIFI_TEST_CONNECT
    {
        uwh_wifi_bss_info_t bss;
    
        /* Try to associate the network */
        /* When association is completed - net_enable will be called */

        jprintf("Connecting to '%s'\n",
            CONFIG_JHOST_WIFI_TEST_CONNECT_TO_SSID);
            
        j_memset(&bss, 0, sizeof(uwh_wifi_bss_info_t));

        bss.ssid_len = j_strlen(CONFIG_JHOST_WIFI_TEST_CONNECT_TO_SSID);

        if (bss.ssid_len > 32)
        {
            jprintf("Error: SSID (%d) is over 32 characters\n", bss.ssid_len);
            return UWE_INVAL;
        }

        j_memcpy(bss.ssid, CONFIG_JHOST_WIFI_TEST_CONNECT_TO_SSID, bss.ssid_len);
        
#ifdef CONFIG_JHOST_WIFI_TEST_WEP_KEY
        bss.wep_key_index = CONFIG_JHOST_WIFI_TEST_WEP_KEY_INDEX;
        bss.wep_key_len = j_strlen(CONFIG_JHOST_WIFI_TEST_WEP_KEY);

        if ((bss.wep_key_len != 5) && (bss.wep_key_len != 13))
        {
            jprintf("Error: WEP Key must be 5 or 13 characters\n");
            return UWE_INVAL;
        }

        j_memcpy(bss.wep_key, CONFIG_JHOST_WIFI_TEST_WEP_KEY, bss.wep_key_len);

        jprintf("wep key set, length: %d index: %d\n", bss.wep_key_len,
            bss.wep_key_index);
#endif

#ifdef CONFIG_JHOST_WIFI_TEST_WPA_KEY
        bss.wpa_key_len = j_strlen(CONFIG_JHOST_WIFI_TEST_WPA_KEY);

        if (bss.wpa_key_len > 64)
        {
            jprintf("Error: WPA Key (%d) is over 64 characters\n",
                bss.wpa_key_len);

            return UWE_INVAL;
        }

        j_memcpy(bss.wpa_key, CONFIG_JHOST_WIFI_TEST_WPA_KEY,
            bss.wpa_key_len);

        jprintf("wpa key set, length: %d\n", bss.wpa_key_len);
#endif

        rc = wifi_cbs.uwh_wifi_associate(app_ctx, &bss);
        if (rc)
        {
            jprintf("select_network: Failed to associate to network %s\n",
                bss.ssid);
            goto Exit;
        }
    }
#endif

Exit:
    return rc;
}

void wifi_scan_app_assoc_completed(app_ctx_h ctx)
{
    jprintf("wifi_scan_app_assoc_completed: Entered\n");
}

result_t wifi_scan_app_attach(app_ctx_h appctx, 
    uwh_wifi_extension_cb_t *wifi_ext)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("wifi_attach");

    /* Scan for WiFi Access Points */
    /* When finished, net_scan_finished will be called */
    rc = wifi_ext->uwh_wifi_bssid_list_scan(appctx);
    if (rc)
    {
        DBG_E(DPORT_NET, ("%s: Failed performing scan - %s\n", fname,
            uwe_str(rc)));
        goto Exit;
    }

    wifi_cbs = *wifi_ext;
    app_ctx = appctx;

Exit:
    return rc;
}

void wifi_scan_app_detach(app_ctx_h ctx)
{
    jprintf("wifi_scan_app_detach: Entered\n");
    app_ctx = NULL;
}

void net_scan_finished(netdev_h dev, result_t status)
{
    jprintf("net_scan_finished: Entered. status %s\n", uwe_str(status));

    if (status)
        return;
    show_scan_results();

    select_network();
}

