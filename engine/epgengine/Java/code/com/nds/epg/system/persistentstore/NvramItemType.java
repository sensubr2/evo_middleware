/********************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.persistentstore                   *
 *  File Name           :  NvramItemType.java                                   *
 *  Author              :  Barathi Raja B                                       *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface values describe the Nvram Item Types,      *
 *                          which JEPG can RESET NVRAM items                    *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.system.persistentstore;

/**
 * Interface values describe the Nvram Item Types, which JEPG can RESET NVRAM
 * items using method
 *
 * @link
 *       com.nds.epg.system.persistentstore.PersistentStoreManager#resetSettings(
 *       int[] nvramItemArray ) This values are on par with
 *       "enum NVRAM_ITEM_ID in Nvram.h" It is to be updated, whenever there is
 *       a change in "enum NVRAM_ITEM_ID in Nvaram.h" of native layer
 */
public interface NvramItemType {

	/* public static final int NV_NV_VERSION = 0; not exposed to JEPG */
	public static final int NV_GENERAL_SETTINGS = 1;
	public static final int NV_ACTIVE_USER = 2;
	public static final int NV_XTV_GENERAL_SETTINGS = 3;
	public static final int NV_DOLBY_DIGITAL_SETTINGS = 4;
	public static final int NV_LAST_TUNED_CHANNEL = 5;
	public static final int NV_ENTRY_POINT = 6;
	public static final int NV_BLOCKED_CHANNEL = 7;
	public static final int NV_FAVORITE_CHANNEL = 8;
	public static final int NV_USER = 9;
	public static final int NV_BOOKED_PROGRAM = 10;
	public static final int NV_CURRENCY_FORMAT = 11;
	public static final int NV_EPG_BUFFER = 12;
	public static final int NV_LNB_CONFIG = 13;
	public static final int NV_NETWORK_CONFIG = 14;
	public static final int NV_NETWORK_INFO = 15;
	public static final int NV_OTHER_NETWORK_SERVICE_INFO = 16;
	public static final int NV_SCART_SETTINGS = 17;
	public static final int NV_HD_SETTINGS = 18;
	/* public static final int NV_SPARE = 19; not exposed to JEPG */
	public static final int NV_SATCR_CONFIG = 20;
	public static final int NV_AUDIO_CONTROL = 21;
	public static final int NV_IPCONFIG_CONTROL = 22;
	public static final int NV_AUTO_STANDBY_SETTINGS = 23;
	public static final int NV_REMOTE_BOOKING = 24;
	public static final int NV_PPCCONFIG_PARAMS = 25;
	public static final int NV_BOOKED_PROGRAM_HISTORY = 26;
	/*
	 * NV_LNB_CONFIGEX is removed from Engine Nvram item id . Since Core has
	 * depricated the APi to set 22Khz
	 *
	 * @see InterfaceTransportStreamManager# set22KHzTone public static final
	 * int NV_LNB_CONFIGEX = 27;
	 */
	public static final int NV_BISS_CONFIG = 28;
	public static final int NV_DU_CFG = 29;
	public static final int NV_CALLER_ID = 30;
	/*
	 * NV_CORE_MODEM_SETTINGS is removed from the Engine NVRAM item id and added
	 * in the Core item id with new item value as 0xFF01
	 */
	/*
	 * DU diagnostics should not be reset separately since they are copied from
	 * DU cfg only when the DU is successfully processed by EPG. Resetting this
	 * will prevent the EPG from getting the correct DU diagnostics.
	 */
	/* public static final int NV_DU_DIAGNOSTICS = 32; not exposed to JEPG */
	public static final int NV_CARD_SLOT_PPVDATA = 33;
	/* public static final int NV_BOX_INFO = 34; not exposed to JEPG */
	/* public static final int NV_USER_MONITORING = 35; not exposed to JEPG */
	public static final int NV_HOME_TS_REF = 36;
	public static final int NV_PIN_CONTROL = 37;
	public static final int NV_SECONDARY_PIN_CONTROL = 38;
	/* public static final int NV_OCT_SERVER_INFO = 39; not exposed to JEPG */
	public static final int NV_STORAGE_DEVICE_INFO = 40;
	/* public static final int NV_THEME_INFO = 41; not exposed to JEPG */
	public static final int NV_SCREENSAVER_SETTINGS = 42;
	public static final int NV_STORAGE_DEVICE_CONTROL = 43;
	public static final int NV_FRONT_END_TYPE = 44;
	public static final int NV_PASSIVE_STANDBY_SETTINGS = 45;
	/* public static final int NV_NIT_PASSPHRASE = 46; not exposed to JEPG */
	/* public static final int NV_BAT_PASSPHRASE = 47; not exposed to JEPG */
	public static final int NV_AUTOFAV_SUPPRESSED_SVCS = 48;
	public static final int NV_AUTOFAV_SUPPRESSED_GENRES = 49;
	public static final int NV_RETURNPATH_CONFIG = 50;
	public static final int NV_REGION_INFO = 51;
	public static final int NV_USER_PROFILE = 52;
	/* public static final int NV_STARTUP_SERVICE = 53; not exposed to JEPG */
	public static final int NV_MEDIA_CONTROL = 54;
	public static final int NV_EPG_SERVICE_LIST_INFO = 55;
	public static final int NV_GLOBAL_SEARCH_HISTORY = 56;
	/*
	 * public static final int NV_SUBSCRIPTION_EXPIRATION_INFO = 57; not exposed
	 * to JEPG
	 */
	public static final int NV_GIRGIT_EMM_CFG = 58;
	public static final int NV_PROFILE_SERVICE_LIST = 59;
	public static final int NV_AUTOFAV_CONFIG = 60;
	public static final int NV_UPNP_DEVICE_SETTINGS = 61;
	public static final int NV_WIFI_INFORMATION = 62;
	/* public static final int NV_DATA_CORRUPTION = 63; not exposed to JEPG */
	/*
	 * public static final int NV_PREPAID_SERVICE_EXPIRATION = 64; not exposed
	 * to JEPG
	 */
	public static final int NV_WISH_LIST = 65;
	public static final int NV_GENERAL_SETTINGS_EX = 66;
	public static final int NV_CUG_EPG_INFO = 67;
	public static final int NV_SERVER_URL_INFO = 68;
	public static final int NV_FRONTEND_CONFIG = 69;
	public static final int NV_CUSTOM_OSD_SETTINGS = 70;
	/*
	 * public static final int NV_APP_MENU_BLOCK_CONFIG = 71; not exposed to
	 * JEPG
	 */
	public static final int NV_ACTIVE_VIDEO_OUTPUT_PORT = 72;
	public static final int NV_PLAYBACK_CONTROL = 73;
	public static final int NV_SYSTEM_SETTINGS = 74;
	public static final int NV_LNB_CONNECTION_CONFIG = 75;
	/* public static final int NV_EPG_ADS_CONFIG = 76; not exposed to JEPG */
	/* public static final int NV_ACCOUNT_BALANCE = 77; not exposed to JEPG */
	public static final int NV_UNIFIED_CONTENT_IDENTIFIER = 78;
	public static final int NV_CUSTOM_SERVICE = 79;
	public static final int NV_BOX_PURCHASE_MODE = 80;
	public static final int NV_SD_OSD_SAFE_AREA = 81;
	public static final int NV_REMINDER_ATTRIBUTES = 82;
	/* public static final int NV_STARTUP_SERVICE_EX = 83; not exposed to JEPG */
	public static final int NV_TIME_BASED_BLOCK = 84;
	/* public static final int NV_PPV_CONFIGURATION = 85; not exposed to JEPG */
	public static final int NV_SKIPPED_CHANNEL = 86;
	public static final int NV_DYNAMIC_FONT_DOWNLOAD_CONFIG = 87;
	public static final int NV_NETWORK_CONNECTION_PATH = 88;
	/* public static final int NV_CRITICAL_ERROR = 89; not exposed to JEPG */
	public static final int NV_MEDIASERVER_SETTINGS = 90;
	/* public static final int NV_WISH_LIST_EX = 91; not exposed to JEPG */
	/*
	 * public static final int NV_EPG_PREF_LANG_SETTINGS = 92; not exposed to
	 * JEPG
	 */
	/* public static final int NV_STARTUP_SERVICE_REF = 93; not exposed to JEPG */
	public static final int NV_PBIT_DC_VIDEO_MODE = 94;
	public static final int NV_STARTUP_SERVICE_ENABLE_STATUS = 95;
	/*
	 * public static final int NV_PRIMETIME_SETTINGS = 96; not exposed to
	 * JEPG
	 */
	/*
	 * public static final int NV_ACCOUNT_BALANCE_INFO_EX = 97; not exposed to
	 * JEPG
	 */
	public static final int NV_EDID_CONFIG = 98;
	public static final int NV_BOOTUP_AD_CONFIG = 99;
	public static final int NV_PIP_SETTINGS = 100;
	public static final int NV_PARENTAL_SETTINGS = 101;
	public static final int NV_SATCR_EXTENDED_SETTINGS = 102;
	public static final int NV_INSTALLATION_MODE = 103;
	/*
	 * public static final int NV_BT_ADAPTER_DEVICE_SETTINGS = 104; not exposed to
	 * JEPG
	 */
	/*
	 * public static final int NV_RECOMMENDATION_SETTINGS = 105; not exposed to
	 * JEPG
	 */
	/*
	 * public static final int NV_EULA_SETTINGS = 106; not exposed to
	 * JEPG
	 */
	/*
	 *  NV_ALL_ITEM won't reset NV_MOCA_SETTINGS. 
	 *  Application has to explicitly reset NV_MOCA_SETTINGS if required.
	 */
	public static final int NV_MOCA_SETTINGS = 107;
	/*
	 * public static final int NV_NUANCE_SETTINGS = 108; not exposed to
	 * JEPG
	 */
	 /*
	 * public static final int NV_LOW_BALANCE_INFO = 109; not exposed to
	 * JEPG
	 */
	public static final int NV_ADULT_FILTERING_SETTINGS = 110;

	/*
	 * public static final int NV_HOUSEHOLD_INFO = 111; not exposed to JEPG
	 */

	public static final int NV_BLOCKED_SERVICE_CATEGORY = 112;
	/*
	 * public static final int NV_IPC_SW_IMAGE_INFO = 113; not exposed to
	 * JEPG
	 */
	 /*
	  * public static final int NV_WIFI_AP_SETTINGS = 114; not exposed to
	  * JEPG
	  */
	  /*
	  * public static final int NV_LOCAL_PVR_INFO = 115; not exposed to
	  * JEPG
	  */
    /*
     * public static final int NV_ODU_REPROGRAMMING_INFO = 116; reserving for 
     * reprogramming
     */
	 /*
	  * public static final int NV_DAI_INFO = 117; not exposed to
	  * JEPG
	  */
	/*
     * public static final int NV_OAUTH_INFO = 118; not exposed to
     * JEPG
     */
     public static final int NV_QRCODE_URL_INFO = 119;
    /*
     * public static final int NV_RTN_INFO = 120; not exposed to
     * JEPG
     */
     public static final int NV_DCSS_LNB_INFO = 121;

     /*
     * public static final int NV_ON_SCREEN_LANGUAGE = 122; not exposed to
     * JEPG
     */

     public static final int NV_PERIODIC_REBOOT_INFO = 123;

    /*
     * public static final int NV_NOSIGNAL_DESC_DATA = 124; not exposed to
     * JEPG
     */

    /*
     * public static final int NV_CHANNEL_SEG_INFO   = 125; not exposed to
     * JEPG
     */
    public static final int NV_HDMI_CEC_SETTINGS = 126;
    public static final int NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO = 127;
     /*******************************************************************************/
    /******************** ALWAYS INSERT NEW ITEMS ON TOP OF THIS ********************/
    /*******************************************************************************/
    public static final int NV_ALL_ITEM = 128;
	/*
	 * public static final int NV_CORE_GENERAL_SETTINGS = 0xFF00; not exposed to
	 * JEPG
	 */
	public static final int NV_CORE_MODEM_SETTINGS = 0xFF01;
}
