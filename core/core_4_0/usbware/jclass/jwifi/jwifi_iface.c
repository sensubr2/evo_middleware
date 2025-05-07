/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>
#include "uw_host_wifi.h"

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_bss_table.h"
#include "jwifi_stm.h"
#include "jwifi_arcfour.h"
#include "jrt_adapter.h"
#include "jrt_rx.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_if.h"
#include "jwifi_tx_data.h"
#include "jwifi_wep.h"
#include "jwifi_wpa.h"

uwh_wifi_callbacks_t *os_cbs = NULL;

/****************************************************************************/
/* Internal functions                                                       */
/****************************************************************************/

static result_t get_sc(uwh_wifi_app_context_t *app_ctx, jrt_softc_t **sc)
{
    *sc = NULL;
   
    if (!app_ctx)
    {
        DBG_E(DHOST_WIFI, ("get_sc: Invalid os context\n"));
        return UWE_INVAL;
    }

    if (!app_ctx->drv_h)
    {
        DBG_E(DHOST_WIFI, ("get_sc: Invalid driver context\n"));
        return UWE_INVAL;
    }

    *sc = (jrt_softc_t *)app_ctx->drv_h;

    return UWE_OK;
}

static uint8_t uwh_bg_ch_to_wifi_bg_ch(uint8_t uwh_ch)
{
    switch (uwh_ch)
    {
    case UWH_WIFI_CH_BG_01_11:
        return REGION_0_BG_BAND;
    case UWH_WIFI_CH_BG_01_13:
        return REGION_1_BG_BAND;
    case UWH_WIFI_CH_BG_01_14:
        return REGION_2_BG_BAND;
    case UWH_WIFI_CH_BG_10_11:
        return REGION_3_BG_BAND;
    case UWH_WIFI_CH_BG_10_13:
        return REGION_4_BG_BAND;
    case UWH_WIFI_CH_BG_14_14:
        return REGION_5_BG_BAND;
    case UWH_WIFI_CH_BG_03_09:
        return REGION_6_BG_BAND;
    case UWH_WIFI_CH_BG_05_13:
        return REGION_7_BG_BAND;
    default:
        break;
    }
   
    return REGION_MAXIMUM_BG_BAND + 1;
}

static uint8_t uwh_a_ch_to_wifi_a_ch(uint8_t uwh_ch)
{
    switch (uwh_ch)
    {
    case UWH_WIFI_CH_A_149_161:
        return REGION_0_A_BAND;
    case UWH_WIFI_CH_A_149_165:
        return REGION_1_A_BAND;
    case UWH_WIFI_CH_A_034_046:
        return REGION_2_A_BAND;
    case UWH_WIFI_CH_A_034_064:
        return REGION_3_A_BAND;
    case UWH_WIFI_CH_A_036_140:
        return REGION_4_A_BAND;
    case UWH_WIFI_CH_A_036_165:
        return REGION_5_A_BAND;
    case UWH_WIFI_CH_A_036_048:
        return REGION_6_A_BAND;
    case UWH_WIFI_CH_A_036_064:
        return REGION_7_A_BAND;
    case UWH_WIFI_CH_A_036_064_149_165:
        return REGION_8_A_BAND;
    case UWH_WIFI_CH_A_052_064:
        return REGION_9_A_BAND;
    case UWH_WIFI_CH_A_052_064_149_161:
        return REGION_10_A_BAND;
    default:
        break;
    }
    
    return REGION_MAXIMUM_A_BAND + 1;
}

static jwifi_phy_mode_t uwh_phy_to_wifi_phy(uwh_wifi_phy_mode_t uwh_phy)
{
    switch (uwh_phy)
    {
    case UWH_WIFI_PHY_11BG_MIXED:
        return PHY_11BG_MIXED;
    case UWH_WIFI_PHY_11B:
        return PHY_11B;
    case UWH_WIFI_PHY_11A:
        return PHY_11A;
    case UWH_WIFI_PHY_11ABG_MIXED:
        return PHY_11ABG_MIXED;
    case UWH_WIFI_PHY_11G:
        return PHY_11G;
    }

    return UWH_WIFI_PHY_11BG_MIXED;
}

static uint8_t wifi_auth_to_uwh_auth(uint8_t wifi_auth_mode)
{
    switch (wifi_auth_mode)
    {
    case JWIFI_AUTH_MODE_OPEN:
        return UWH_WIFI_AUTH_MODE_OPEN;
    case JWIFI_AUTH_MODE_SHARED:
        return UWH_WIFI_AUTH_MODE_WEP;
    case JWIFI_AUTH_MODE_WPA_PSK:
        return UWH_WIFI_AUTH_MODE_WPA_PSK;
    case JWIFI_AUTH_MODE_WPA2_PSK:
        return UWH_WIFI_AUTH_MODE_WPA2_PSK;
    default:
        break;
    }

    return UWH_WIFI_AUTH_MODE_UNSUPPORTED;
}

static void wifi_bss_to_uwh_bss(jwifi_bss_t *wifi_bss,
    uwh_wifi_bss_info_t *uwh_bss)
{
    j_memcpy(uwh_bss->bssid, wifi_bss->bssid, MAC_ADDR_LEN);
    j_memcpy(uwh_bss->ssid, wifi_bss->ssid.ssid, MAX_LEN_OF_SSID);
    uwh_bss->ssid_len = wifi_bss->ssid.len;
    uwh_bss->bss_type = wifi_bss->bss_type;
    uwh_bss->channel = wifi_bss->channel;
    uwh_bss->auth_mode = wifi_auth_to_uwh_auth(wifi_bss->auth_mode);
    uwh_bss->rate_mbps = wifi_bss->max_rate_mbps;
    uwh_bss->rssi = wifi_bss->rssi;
}

/****************************************************************************/
/* API                                                                      */
/****************************************************************************/

result_t uwh_wifi_register(uwh_wifi_callbacks_t *cbs)
{
    DBG_V(DHOST_WIFI, ("uwh_wifi_register: Enter\n"));

    if (!cbs)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_register: Error - Null pointer"));
        return UWE_INVAL;
    }

    if (os_cbs)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_register: Error - Already registered"));
        return UWE_BUSY;
    }
    
    os_cbs = cbs;
            
    DBG_V(DHOST_WIFI, ("uwh_wifi_register: OK\n"));

    return UWE_OK;
}

void uwh_wifi_unregister(void)
{
    os_cbs = NULL;
}

result_t uwh_wifi_get_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_get_mac_address: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_get_mac_address: Problem to get software "
            "context\n"));
        return rc;
    }

    if (!mac_address)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_get_mac_address: Invalid mac pointer\n"));
        return UWE_INVAL;
    }
    
    jwifi_mac_copy(mac_address, sc->mac_address);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_get_mac_address: OK\n"));

    return UWE_OK;
}

result_t uwh_wifi_set_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_set_mac_address: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_set_mac_address: Problem to get software "
            "context\n"));
        return rc;
    }

    if (sc->connected)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_set_mac_address: Device connected, "
            "disconnect the device first\n"));
        return UWE_BUSY;
    }
        
    if (!mac_address)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_set_mac_address: Invalid mac pointer\n"));
        return UWE_INVAL;
    }
   
    jwifi_mac_copy(sc->mac_address, mac_address);
    jwifi_adapter_set_mac_address(sc);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_set_mac_address: OK\n"));

    return UWE_OK;
}

result_t uwh_wifi_set_phy_mode(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_phy_mode_t phy_mode, uint8_t ch_list_id)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;
    jwifi_phy_mode_t phy;
    uint8_t region;

    DBG_V(DHOST_WIFI, ("uwh_wifi_set_phy_mode: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_set_phy_mode: Problem to get "
            "software context\n"));
        return rc;
    }

    if (sc->connected)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_set_phy_mode: Device connected, "
            "disconnect the device first\n"));
        return UWE_BUSY;
    }

    phy = uwh_phy_to_wifi_phy(phy_mode);
        
    switch (phy)
    {
    case PHY_11BG_MIXED:
    case PHY_11B:
    case PHY_11G:
        region = uwh_bg_ch_to_wifi_bg_ch(ch_list_id);
        if (region > REGION_MAXIMUM_BG_BAND)
        {
            DBG_E(DHOST_WIFI, ("uwh_wifi_set_phy_mode: Invalid BG channel "
                "list index (%d)\n", ch_list_id));
            return UWE_INVAL;
        }

        sc->ad.port_cfg.country_region = region;

        break;

    case PHY_11A:
    case PHY_11ABG_MIXED:
        region = uwh_a_ch_to_wifi_a_ch(ch_list_id);
        if (region > REGION_MAXIMUM_A_BAND)
        {
            DBG_E(DHOST_WIFI, ("uwh_wifi_set_phy_mode: Invalid A channel "
                "list index (%d)\n", ch_list_id));
            return UWE_INVAL;
        }

        sc->ad.port_cfg.country_region_for_a_band = region;

        break;
    }

    jwifi_adapter_set_phy_mode(sc, phy);
    jwifi_adapter_set_desired_rates(sc, -1);
        
    DBG_V(DHOST_WIFI, ("uwh_wifi_set_phy_mode: OK\n"));

    return UWE_OK;
}

result_t uwh_wifi_update_assoc_info(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;
    jwifi_wep_t *wep = (jwifi_wep_t *)sc->wep;
    jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;

    DBG_V(DHOST_WIFI, ("uwh_wifi_update_assoc_info: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_update_assoc_info: Problem to get software "
            "context\n"));
        return rc;
    }

    if (!bss)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_update_assoc_info: Invalid bss "
            "pointer\n"));
        return UWE_INVAL;
    }

    j_memset(bss, 0, sizeof(uwh_wifi_bss_info_t));

    if (!sc->connected)
        goto Exit;

    jwifi_mac_copy(bss->bssid, sc->link.bssid);
    j_memcpy(bss->ssid, sc->link.ssid.ssid, sc->link.ssid.len);
    bss->ssid_len = sc->link.ssid.len;
    bss->auth_mode = wifi_auth_to_uwh_auth(sc->sec_ctx.auth_mode);
    j_memcpy(bss->wpa_key, wpa->key, wpa->key_len);
    bss->wpa_key_len = wpa->key_len;
    j_memcpy(bss->wep_key, wep->key, wep->key_len);
    bss->wep_key_len = wep->key_len;
    bss->wep_key_index = wep->key_idx;
    bss->bss_type = sc->link.bss_type;
    bss->channel = sc->link.channel;
    bss->is_connected = 1;
    bss->rate_mbps = sc->link.max_rate_mbps;
    bss->rssi = sc->link.rssi;
    
Exit:

    DBG_V(DHOST_WIFI, ("uwh_wifi_update_assoc_info: OK\n"));

    return UWE_OK;
}

result_t uwh_wifi_bssid_list_scan(uwh_wifi_app_context_t *app_ctx)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_scan: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_scan: Problem to get software "
            "context\n"));
        return rc;
    }

    if (jwifi_mlme_stm_get_state(sc->mlme, IF_STATE_MACHINE) !=
        STM_IF_STATE_IDLE)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_scan: IF Busy\n"));
        return UWE_BUSY;
    }

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE, STM_IF_MSG_SCAN_START, 0,
        NULL);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_scan: Done(%d)\n", rc));

    return rc;
}

result_t uwh_wifi_bssid_list_get_first(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_get_first: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_get_first: Problem to get "
            "software context\n"));
        return rc;
    }

    if (!bss)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_get_first: Invalid bss "
            "pointer\n"));
        return UWE_INVAL;
    }
    
    j_memset(bss, 0, sizeof(uwh_wifi_bss_info_t));
    
    if (!jwifi_bss_table_move_first(&sc->scan_table))
        return UWE_NOENT;
   
    wifi_bss_to_uwh_bss(jwifi_bss_table_get(&sc->scan_table), bss);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_get_first: OK\n"));

    return UWE_OK;
}

result_t uwh_wifi_bssid_list_get_next(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_get_next: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_get_next: Problem to get "
            "software context\n"));
        return rc;
    }

    if (!bss)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_bssid_list_get_next: Invalid bss "
            "pointer\n"));
        return UWE_INVAL;
    }
    
    j_memset(bss, 0, sizeof(uwh_wifi_bss_info_t));
    
    if (!jwifi_bss_table_move_next(&sc->scan_table))
        return UWE_NOENT;
   
    wifi_bss_to_uwh_bss(jwifi_bss_table_get(&sc->scan_table), bss);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_bssid_list_get_next: OK\n"));

    return UWE_OK;
}

#define ASSOC_METHOD_BSSID      0x01
#define ASSOC_METHOD_SSID       0x10

result_t uwh_wifi_associate(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;
    uint8_t assoc_method = 0;

    DBG_V(DHOST_WIFI, ("uwh_wifi_associate: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Problem to get software "
            "context\n"));
        return rc;
    }

    if (!bss)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Invalid bss pointer\n"));
        return UWE_INVAL;
    }

    if (jwifi_mlme_stm_get_state(sc->mlme, IF_STATE_MACHINE) !=
        STM_IF_STATE_IDLE)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_associate: IF Busy\n"));
        return UWE_BUSY;
    }

    assoc_method = jwifi_ssid_ex_valid(bss->ssid, bss->ssid_len) << 1;
    assoc_method |= jwifi_mac_valid(bss->bssid);

    if (!assoc_method)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Invalid bssid and ssid\n"));
        return UWE_INVAL;
    }

    switch (bss->auth_mode)
    {
    case UWH_WIFI_AUTH_MODE_OPEN:
        break;

    case UWH_WIFI_AUTH_MODE_WEP:
        rc = jwifi_wep_set_key((jwifi_wep_t *)sc->wep, bss->wep_key_index,
            bss->wep_key, bss->wep_key_len);
        if (rc)
        {
            DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Can not set WEP key (%d)\n",
                rc));
            return rc;
        }

        break;

    case UWH_WIFI_AUTH_MODE_WPA_PSK:
    case UWH_WIFI_AUTH_MODE_WPA2_PSK:
        rc = jwifi_wpa_set_key((jwifi_wpa_t *)sc->wpa, bss->wpa_key,
            bss->wpa_key_len);
        if (rc)
        {
            DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Can not set WPA key (%d)\n",
                rc));
            return rc;
        }

        break;

    default:
        DBG_E(DHOST_WIFI, ("uwh_wifi_associate: Unsupported auth mode %d\n",
            bss->auth_mode));
        return UWE_INVAL;
    }

    if (assoc_method & ASSOC_METHOD_BSSID)
    {
        jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
            STM_IF_MSG_ASSOC_BSSID_START, MAC_ADDR_LEN, bss->bssid);
    }
    else
    {
        jwifi_ssid_t ssid;

        j_memcpy(ssid.ssid, bss->ssid, bss->ssid_len);
        ssid.len = bss->ssid_len;

        jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
            STM_IF_MSG_ASSOC_SSID_START, sizeof(jwifi_ssid_t), &ssid);
    }

    DBG_V(DHOST_WIFI, ("uwh_wifi_set_associate: OK\n"));

    return rc;
}

result_t uwh_wifi_disassociate(uwh_wifi_app_context_t *app_ctx)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;

    DBG_V(DHOST_WIFI, ("uwh_wifi_disassociate: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_disassociate: Problem to get software "
            "context\n"));
        return rc;
    }

    if (jwifi_mlme_stm_get_state(sc->mlme, IF_STATE_MACHINE) !=
        STM_IF_STATE_IDLE)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_disassociate: IF Busy\n"));
        return UWE_BUSY;
    }
    
    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE, STM_IF_MSG_DISASSOC_START, 0,
        NULL);

    DBG_V(DHOST_WIFI, ("uwh_wifi_disassociate: OK\n"));

    return rc;
}

result_t uwh_wifi_start_xmit(uwh_wifi_app_context_t *app_ctx, uint8_t *data, 
    uint32_t len, uwh_wifi_tx_h tx_h)
{
    result_t rc = UWE_OK;
    jrt_softc_t *sc;
    jwifi_packet_t *packet;

    DBG_V(DHOST_WIFI, ("uwh_wifi_start_xmit: Enter\n"));
    
    rc = get_sc(app_ctx, &sc);
    if (rc)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_start_xmit: Problem to get software "
            "context\n"));
        return rc;
    }

    if (!data)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_start_xmit: Invalid data pointer\n"));
        return UWE_INVAL;
    }

    if (!len)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_start_xmit: Zero data length\n"));
        return UWE_INVAL;
    }

    packet = (jwifi_packet_t *)jmalloc(sizeof(jwifi_packet_t), M_ZERO);
    if (!packet)
    {
        DBG_E(DHOST_WIFI, ("uwh_wifi_start_xmit: No memory to allocate packet "
            "structure\n"));
        return UWE_NOMEM;
    }
    
    packet->sc = (void *)sc;
    packet->len = len;
    packet->data = data;
    packet->priv = (void *)tx_h;

    jwifi_tx_data_send(sc, packet);
    
    DBG_V(DHOST_WIFI, ("uwh_wifi_start_xmit: OK\n"));

    return UWE_OK;
}

