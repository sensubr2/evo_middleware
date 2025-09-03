/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_H_
#define _JWIFI_H_

#define UWH_WIFI_MAC_ADDR_LEN		6
#define UWH_WIFI_MAX_LEN_OF_SSID	32
#define UWH_WIFI_MAX_LEN_OF_WPA_KEY	64
#define UWH_WIFI_MAX_LEN_OF_WEP_KEY	13

#define UWH_WIFI_BSS_ADHOC		0
#define UWH_WIFI_BSS_INFRA		1

#define UWH_WIFI_CH_BG_01_11		0
#define UWH_WIFI_CH_BG_01_13		1
#define UWH_WIFI_CH_BG_01_14		2
#define UWH_WIFI_CH_BG_10_11		3
#define UWH_WIFI_CH_BG_10_13		4
#define UWH_WIFI_CH_BG_14_14		5
#define UWH_WIFI_CH_BG_03_09		6
#define UWH_WIFI_CH_BG_05_13		7

#define UWH_WIFI_CH_A_149_161		0
#define UWH_WIFI_CH_A_149_165		1
#define UWH_WIFI_CH_A_034_046		2
#define UWH_WIFI_CH_A_034_064		3
#define UWH_WIFI_CH_A_036_140		4
#define UWH_WIFI_CH_A_036_165		5
#define UWH_WIFI_CH_A_036_048		6
#define UWH_WIFI_CH_A_036_064		7
#define UWH_WIFI_CH_A_036_064_149_165	8
#define UWH_WIFI_CH_A_052_064		9
#define UWH_WIFI_CH_A_052_064_149_161	10

/* Authentication modes */

typedef enum {
    UWH_WIFI_AUTH_MODE_OPEN = 0,
    UWH_WIFI_AUTH_MODE_WEP,
    UWH_WIFI_AUTH_MODE_WPA_PSK,
    UWH_WIFI_AUTH_MODE_WPA2_PSK,    
    UWH_WIFI_AUTH_MODE_UNSUPPORTED
} uwh_wifi_auth_mode_t;

/* PHY modes */

typedef enum {
    UWH_WIFI_PHY_11BG_MIXED = 0,
    UWH_WIFI_PHY_11B,
    UWH_WIFI_PHY_11A,
    UWH_WIFI_PHY_11ABG_MIXED,
    UWH_WIFI_PHY_11G
} uwh_wifi_phy_mode_t;

/* wifi class driver handle */

typedef void *uwh_wifi_drv_h;

/* application (operating system) handle */

typedef void *uwh_wifi_app_h;

/* operating transmit handle */

typedef void *uwh_wifi_tx_h;

/* Application (operating system) context */

typedef struct uwh_wifi_app_context
{
    uwh_wifi_app_h	app_h;	/* Application (operating system) handle	*/
    uwh_wifi_drv_h	drv_h;	/* Driver private handle			*/
} uwh_wifi_app_context_t;

typedef struct uwh_wifi_callbacks
{
    /***
     * Function:	attach
     * Description:	Driver calls this function once when device attached
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * Return:		Must return 0 if success, or error code
     ***/
    
    result_t	(*attach)(uwh_wifi_app_context_t *app_ctx);

    /***
     * Function:	detach
     * Description:	Driver calls this function once when device detached
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * Return:		None
     ***/
    
    void	(*detach)(uwh_wifi_app_context_t *app_ctx);

    /***
     * Function:	tx_complete
     * Description:	Driver calls this function when out transfer
     * 			completed
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * 	tx_h:		Transmit handler
     * 	status:	0 - Success;
     * 		Non zero - error (see error codes);
     * Return:		None
     ***/
    
    void	(*tx_complete)(uwh_wifi_app_context_t *app_ctx,
				uwh_wifi_tx_h tx_h, result_t status);

    /***
     * Function:	rx_complete
     * Description:	Driver calls this function when in packet completed
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * 	data:		Pointer to data buffer of the packet
     * 	len:		Length of the data
     * Return:		None
     ***/
    
    void	(*rx_complete)(uwh_wifi_app_context_t *app_ctx,
				uint8_t *data, uint16_t len);
    /***
     * Function:	scan_finished
     * Description:	Driver calls this function when scan process
     * 			has finished
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * 	status:		0 - Success;
     * 			Non zero - error (see error codes);
     * Return:		None
     ***/

    void	(*scan_finished)(uwh_wifi_app_context_t *app_ctx,
				result_t status);
    /***
     * Function:	association_finished
     * Description:	Driver calls this function when association process
     * 			has finished
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * 	status:		0 - Success;
     * 			Non zero - error (see error codes);
     * 	rate:		Connection transfer rate in mbps
     * Return:		None
     ***/

    void	(*association_finished)(uwh_wifi_app_context_t *app_ctx,
	                        result_t status, uint32_t rate);
    /***
     * Function:	disassociation_finished
     * Description:	Driver calls this function when disassociation process
     * 			has finished
     * Parameters:
     * 	app_ctx:	Pointer to uwh_wifi_app_context_t structure
     * 	status:		0 - Success;
     * 			Non zero - error (see error codes);
     * Return:		None
     ***/

    void	(*disassociation_finished)(uwh_wifi_app_context_t *app_ctx,
	                        result_t status);
    
} uwh_wifi_callbacks_t;

typedef struct uwh_wifi_bss_info_s {
    
    /* (RW) BSSID (mac address of AP) */
    uint8_t	bssid[UWH_WIFI_MAC_ADDR_LEN];
   
    /* (RW) SSID (name) of AP */
    uint8_t	ssid[UWH_WIFI_MAX_LEN_OF_SSID];

    /* (RW) Length of the SSID */
    uint8_t	ssid_len;

    /* (RW) Authentication mode: one of uwh_wifi_auth_mode_t */
    uint8_t	auth_mode;
    
    /* (RW) Key for WPA auth mode (from 8 to 63 characters or 64 HEX */
    uint8_t	wpa_key[UWH_WIFI_MAX_LEN_OF_WPA_KEY];

    /* (RW) length of WPA key (from 8 to 63 or 64) */
    uint8_t	wpa_key_len;
    
    /* (RW) Key for WEP auth mode (5 or 13 bytes */
    uint8_t	wep_key[UWH_WIFI_MAX_LEN_OF_WEP_KEY];

    /* (RW) length of WEP key (5 or 13) */
    uint8_t	wep_key_len;
    
    /* (RW) index of WEP key (from 0 to 3) */
    uint8_t	wep_key_index;
    
    /* (RO) Type (AP or ADHOC) */
    uint8_t	bss_type;

    /* (RO) Channel */
    uint8_t	channel;
   
    /* (RO) Connection status */
    bool_t	is_connected;
    
    /* (RO) Rate im mbps */
    uint32_t	rate_mbps;

    /* (RO) RSSI from 0 to 100 */
    uint8_t	rssi;
} uwh_wifi_bss_info_t;

/*
 * API
 */

/**
 * Function name:  uwh_wifi_register
 * Description:    Register event callback functions for operating system
 * Parameters:
 *     @cbs: (IN) Pointer to uwh_wifi_callbacks_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_register(uwh_wifi_callbacks_t *cbs);

/**
 * Function name:  uwh_wifi_unregister
 * Description:    Unregister event callback functions for operating system
 * Parameters:	   None
 *
 * Return value:   None
 * Scope:          Global
 **/

void uwh_wifi_unregister(void);

/**
 * Function name:  uwh_wifi_get_mac_address
 * Description:    Get current mac address of the device
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @mac_address:	(OUT) Pointer to mac address buffer
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_get_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address);

/**
 * Function name:  uwh_wifi_set_mac_address
 * Description:    Set new mac address of the device
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @mac_address:	(IN) Pointer to mac address buffer
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_set_mac_address(uwh_wifi_app_context_t *app_ctx,
    uint8_t *mac_address);

/**
 * Function name:  uwh_wifi_set_phy_mode
 * Description:    Set new mac address of the device
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @phy_mode:	(IN) Phy mode from uwh_wifi_phy_mode_t
 *     @ch_list_id:	(IN) Channel list index
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_set_phy_mode(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_phy_mode_t phy_mode, uint8_t ch_list_id);

/**
 * Function name:  uwh_wifi_update_assoc_info
 * Description:    Get current association information
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @bss:		(OUT) Pointer to uwh_wifi_bss_info_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_update_assoc_info(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

/**
 * Function name:  uwh_wifi_bssid_list_scan
 * Description:    Start scan procedure
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 * 
 * NOTE: If returns error, callback will not be called
 **/

result_t uwh_wifi_bssid_list_scan(uwh_wifi_app_context_t *app_ctx);

/**
 * Function name:  uwh_wifi_bssid_list_get_first
 * Description:    Get first item from scan table
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @bss:		(OUT) Pointer to uwh_wifi_bss_info_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_bssid_list_get_first(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

/**
 * Function name:  uwh_wifi_bssid_list_get_next
 * Description:    Get next item from scan table
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @bss: 		(OUT) Pointer to uwh_wifi_bss_info_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 **/

result_t uwh_wifi_bssid_list_get_next(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

/**
 * Function name:  uwh_wifi_associate
 * Description:    Start association with access point
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @bss:		(IN) Pointer to uwh_wifi_bss_info_t structure
 *     @bssid:		(IN) Pointer to BSSID (mac address) of the access point
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 * 
 * NOTE: If returns error, callback will not be called
 **/

result_t uwh_wifi_associate(uwh_wifi_app_context_t *app_ctx,
    uwh_wifi_bss_info_t *bss);

/**
 * Function name:  uwh_wifi_disassociate
 * Description:    Disassociate (disconnect) from access point
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 *
 * NOTE: If returns error, callback will not be called
 **/

result_t uwh_wifi_disassociate(uwh_wifi_app_context_t *app_ctx);

/**
 * Function name:  uwh_wifi_start_xmit
 * Description:    Transmit data packet
 * Parameters:
 *     @app_ctx:	(IN) Pointer to uwh_wifi_app_context_t structure
 *     @data:		(IN) Pointer do data buffer
 *     @len:		(IN) length of the data
 *     @tx_h:		(IN) transmit handler
 *
 * Return value:   0 - Success;
 * 		   Non zero - error (see error codes);
 * Scope:          Global
 *
 * NOTE: If returns error, callback will not be called
 **/

result_t uwh_wifi_start_xmit(uwh_wifi_app_context_t *app_ctx,
    uint8_t *data, uint32_t len, uwh_wifi_tx_h tx_h);

#endif

