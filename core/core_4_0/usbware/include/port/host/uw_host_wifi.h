/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_H_
#define _JWIFI_H_

#define UWH_WIFI_MAC_ADDR_LEN           6       /* MAC address size */
#define UWH_WIFI_MAX_LEN_OF_SSID        32      /* Maximum SSID length */
#define UWH_WIFI_MAX_LEN_OF_WPA_KEY     64      /* Maximum WPA key length */
#define UWH_WIFI_MAX_LEN_OF_WEP_KEY     13      /* Maximum WEP key length */

/* Basic Service Set (BSS) Types */
#define UWH_WIFI_BSS_ADHOC              0       /* Ad hoc network */
#define UWH_WIFI_BSS_INFRA              1       /* Infrastructure network (AP) */

/* Channel Ranges */
/* IEEE 802.11b and 802.11g Channel Ranges */
#define UWH_WIFI_CH_BG_01_11            0
#define UWH_WIFI_CH_BG_01_13            1
#define UWH_WIFI_CH_BG_01_14            2
#define UWH_WIFI_CH_BG_10_11            3
#define UWH_WIFI_CH_BG_10_13            4
#define UWH_WIFI_CH_BG_14_14            5
#define UWH_WIFI_CH_BG_03_09            6
#define UWH_WIFI_CH_BG_05_13            7
/* IEEE 802.11a Channel Ranges */
#define UWH_WIFI_CH_A_149_161           0
#define UWH_WIFI_CH_A_149_165           1
#define UWH_WIFI_CH_A_034_046           2
#define UWH_WIFI_CH_A_034_064           3
#define UWH_WIFI_CH_A_036_140           4
#define UWH_WIFI_CH_A_036_165           5
#define UWH_WIFI_CH_A_036_048           6
#define UWH_WIFI_CH_A_036_064           7
#define UWH_WIFI_CH_A_036_064_149_165   8
#define UWH_WIFI_CH_A_052_064           9
#define UWH_WIFI_CH_A_052_064_149_161   10

/* Authentication Modes */
typedef enum {
    UWH_WIFI_AUTH_MODE_OPEN = 0,
    UWH_WIFI_AUTH_MODE_WEP,
    UWH_WIFI_AUTH_MODE_WPA_PSK,
    UWH_WIFI_AUTH_MODE_WPA2_PSK,    
    UWH_WIFI_AUTH_MODE_UNSUPPORTED
} uwh_wifi_auth_mode_t;

/* PHY Modes */
typedef enum {
    UWH_WIFI_PHY_11BG_MIXED = 0,
    UWH_WIFI_PHY_11B,
    UWH_WIFI_PHY_11A,
    UWH_WIFI_PHY_11ABG_MIXED,
    UWH_WIFI_PHY_11G
} uwh_wifi_phy_mode_t;

/* WiFi Class Driver Context */
typedef void *uwh_wifi_drv_h;

/* Application Context */
typedef void *uwh_wifi_app_h;

/* Contexts Structure (WiFi Class Driver & Application Contexts) */
typedef struct uwh_wifi_app_context
{
    uwh_wifi_app_h      app_h; /* Private application context */
    uwh_wifi_drv_h      drv_h; /* Private WiFi Class Driver context */
} uwh_wifi_app_context_t;

/* Transmit Handle */
typedef void *uwh_wifi_tx_h;

/* Application Callback Functions */
typedef struct uwh_wifi_callbacks
{
    /**
    * Callback:     attach
    * Description:  Device attach application callback.
    *               Performs the required application initialization for
    *               handling the new device, such as resource allocation.
    * Parameters:
    *     @app_ctx: (IN/OUT) Pointer to a contexts structure.
    *                        The Wi-Fi Class Driver passes its context to the
    *                        application via the structure's drv_h field
    *                        (Input), and the function sets the application
    *                        context in the structure's app_h field (Output).
    *
    * Return value: UWE_OK on success; error code on failure.
    * Scope:        Static
    **/
    result_t (*attach)(uwh_wifi_app_context_t *app_ctx);

    /**
    * Callback:     detach
    * Description:  Device detach application callback.
    * Parameters:
    *     @app_ctx: (IN) Pointer to a contexts structure
    *
    * Return value: None
    * Scope:        Static
    **/
    void (*detach)(uwh_wifi_app_context_t *app_ctx);

    /**
    * Callback:     tx_complete
    * Description:  Data packet transmission completion application callback.
    *               The driver calls this function when an OUT packet
    *               transmission, initiated with uwh_wifi_start_xmit(), is
    *               completed.
    * Parameters:
    *     @app_ctx: (IN) Pointer to a contexts structure
    *     @tx_h:    (IN) Transmit handle
    *     @status:  (IN) Transmit result: UWE_OK on success;
    *                                     USBware error code on failure
    *
    * Return value: None
    * Scope:        Static
    **/    
    void (*tx_complete)(uwh_wifi_app_context_t *app_ctx,
        uwh_wifi_tx_h tx_h, result_t status);

   /**
    * Callback:     rx_complete
    * Description:  Network packet received application completion callback.
    * Parameters:
    *     @app_ctx:  (IN) Pointer to a contexts structure
    *     @data:     (IN) Pointer to a data buffer containing the read data
    *     @len:      (IN) Length of the data, in bytes
    *
    * Return:       None
    * Scope:        Static
    **/
    void (*rx_complete)(uwh_wifi_app_context_t *app_ctx, uint8_t *data,
        uint16_t len);

    /**
    * Callback:     scan_finished
    * Description:  Scan process completion application callback.
    * Parameters:
    *     @app_ctx: (IN) Pointer to a contexts structure
    *     @status:  (IN) Scan result: UWE_OK on success;
    *                                 USBware error code on failure
    * Return:       None
    * Scope:        Static
    **/
    void (*scan_finished)(uwh_wifi_app_context_t *app_ctx, result_t status);

    /**
    * Callback:     association_finished
    * Description:  Association process completion application callback.
    * Parameters:
    *     @app_ctx: (IN) Pointer to a contexts structure
    *     @status:  (IN) Association status: UWE_OK on success;
    *                                        USBware error code on failure
    *     @rate:    (IN) Connection transfer rate, in Mbps
    * Return:     None
    * Scope:      Static
    **/
    void (*association_finished)(uwh_wifi_app_context_t *app_ctx,
        result_t status, uint32_t rate);

    /**
    * Callback:     disassociation_finished
    * Description:  Disassociation process completion application callback.
    * Parameters:
    *     @app_ctx: (IN) Pointer to a contexts structure
    *     @status:  (IN) Disassociation status: UWE_OK on success;
    *                                           USBware error code on failure
    * Return:       None
    * Scope:        Static
    **/
    void(*disassociation_finished)(uwh_wifi_app_context_t *app_ctx,
        result_t status);
} uwh_wifi_callbacks_t;

/* 
 * Basic Service Set (BSS) Information Structure
 * RW = Read/Write field - can be updated either by the WiFi Class Driver or by
 *      the application
 * RO = Read-Only field - updated only by the WiFi Class Driver.
 */
typedef struct uwh_wifi_bss_info_s {
    /* (RW) BSSID (AP MAC address) */
   uint8_t     bssid[UWH_WIFI_MAC_ADDR_LEN];
   
    /* (RW) SSID (AP name) */
    /* If both the @bssid and @ssid fields are set, @bssid takes precedence */
    uint8_t     ssid[UWH_WIFI_MAX_LEN_OF_SSID];

    /* (RW) Length of the SSID (@ssid), in bytes */
    uint8_t     ssid_len;

    /* (RW) Authentication mode: one of the uwh_wifi_auth_mode_t values */
    uint8_t     auth_mode;
    
    /* (RW) Wi-Fi Protected Access (WPA) authentication mode key */
    uint8_t     wpa_key[UWH_WIFI_MAX_LEN_OF_WPA_KEY];

    /* (RW) Length of the WPA key (8-63 characters for an ASCII string key, or
     * 64 characters for a hexadecimal string) */
    uint8_t     wpa_key_len;
    
    /* (RW) Wired Equivalent Privacy (WEP) authentication mode key */
    uint8_t     wep_key[UWH_WIFI_MAX_LEN_OF_WEP_KEY];

    /* (RW) Length of the WEP key (5 bytes or 13 bytes) */
    uint8_t     wep_key_len;
    
    /* (RW) WEP key index (0-3) */
    uint8_t     wep_key_index;
    
    /* (RO) BSS Type (UWH_WIFI_BSS_INFRA or UWH_WIFI_BSS_ADHOC) */
    uint8_t     bss_type;

    /* (RO) Channel range to use */
    uint8_t     channel;
   
    /* (RO) Connection status */
    bool_t      is_connected;
    
    /* (RO) Connection rate, in Mbps */
    uint32_t    rate_mbps;

    /* (RO) Received Signal Strength Indication (RSSI) (0 - 100) */
    uint8_t     rssi;
} uwh_wifi_bss_info_t;


/* WiFi Class Driver Functions */
result_t uwh_wifi_register(uwh_wifi_callbacks_t *cbs);

void uwh_wifi_unregister(void);

result_t uwh_wifi_get_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address);

result_t uwh_wifi_set_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address);

result_t uwh_wifi_set_phy_mode(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_phy_mode_t phy_mode, uint8_t ch_list_id);

result_t uwh_wifi_update_assoc_info(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

result_t uwh_wifi_bssid_list_scan(uwh_wifi_app_context_t *app_ctx);

result_t uwh_wifi_bssid_list_get_first(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

result_t uwh_wifi_bssid_list_get_next(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

result_t uwh_wifi_associate(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

result_t uwh_wifi_disassociate(uwh_wifi_app_context_t *app_ctx);

result_t uwh_wifi_start_xmit(uwh_wifi_app_context_t *app_ctx,
    uint8_t *data, uint32_t len, uwh_wifi_tx_h tx_h);

#endif

