/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
Panorama API parameter list file
*/

#ifndef PAN_PARAMS_H
#define PAN_PARAMS_H

#include "panmw_common.h"

/* Versioning */
#define PAN_PARAM_VER PAN_PARAM_MHA_1_20101028
void PAN_PARAM_VER (void);
/* MW code should include: PAN_PARAM_VER (); */
/* PAN code should include: void PAN_PARAM_VER (void){} */

/* param naming conventions
PAN_PARAM_<I|U|B|S|I64|D>_<param_name>
param_name will optionally have 'i's for indicating indexes required for getting the param
*/
#include "libpan.h"

#define PAN_GROUP_MASK_PAN             (((PAN_PARAM)PAN_GROUP_PAN)<<24)
#define PAN_GROUP_MASK_PROJ            (((PAN_PARAM)PAN_GROUP_PROJ)<<24)
#define PAN_GROUP_MASK_MW            (((PAN_PARAM)PAN_GROUP_MW)<<24)
#define PAN_GROUP_MW                   ((PAN_GROUP_t)0U)
#define PAN_GROUP_PAN                  ((PAN_GROUP_t)1U)
#define PAN_GROUP_PROJ                  ((PAN_GROUP_t)2U)
#define PAN_GROUP_LAST                  ((PAN_GROUP_t)3U)


/* Vodafone Params */

#define PAN_PARAM_S_ACCOUNTID                              ((PAN_PARAM)1U) 
#define PAN_PARAM_D_CURRENT_TIME                           ((PAN_PARAM)2U) 
#define PAN_PARAM_U_TIME_OFFSET                            ((PAN_PARAM)3U) 
#define PAN_PARAM_S_STB_FIRMWARE_REV                       ((PAN_PARAM)4U) 
#define PAN_PARAM_S_FIRMWARE_VERSION                       ((PAN_PARAM)5U) 
#define PAN_PARAM_S_BOOT_LOADER_REV                        ((PAN_PARAM)6U) 
#define PAN_PARAM_S_NDS_CHIPID                             ((PAN_PARAM)7U) 
#define PAN_PARAM_U_CURRENT_BIT_RATE                       ((PAN_PARAM)8U) /* ??? Guess this is relating to video decoder? */
#define PAN_PARAM_U_TRANSPORT_ERROR                        ((PAN_PARAM)9U) 
#define PAN_PARAM_U_TS_SYNC_LOSS                           ((PAN_PARAM)10U) /* ??? which group? */
#define PAN_PARAM_U_SYNC_BYTE_ERROR                        ((PAN_PARAM)11U) /* ??? which group? */
#define PAN_PARAM_B_DECRYPTION_PROBLEM                     ((PAN_PARAM)12U) /* ??? video decoder? CA? */
#define PAN_PARAM_U_TV_MODE_IN_USE                         ((PAN_PARAM)13U) 
#define PAN_PARAM_U_OUT_PUT_IN_USE                         ((PAN_PARAM)14U) 
#define PAN_PARAM_U_V_FACTOR                               ((PAN_PARAM)15U) 
#define PAN_PARAM_U_MOS_V                                  ((PAN_PARAM)16U) 
#define PAN_PARAM_U_MOS_A                                  ((PAN_PARAM)17U) 
#define PAN_PARAM_B_PMT_ERROR                              ((PAN_PARAM)18U) /* ??? Maybe we can add another group 'broadcast' for the parameters here? */
#define PAN_PARAM_U_PID_ERROR                              ((PAN_PARAM)19U) 
#define PAN_PARAM_B_PAT_ERROR                              ((PAN_PARAM)20U) 
#define PAN_PARAM_U_PCR_REPETITION_ERROR                   ((PAN_PARAM)21U) 
#define PAN_PARAM_U_PCR_DISCONTINUITY_ERROR                ((PAN_PARAM)22U) 
#define PAN_PARAM_U_PCR_ACCURACY_ERROR                     ((PAN_PARAM)23U) 
#define PAN_PARAM_U_PTS_ERROR                              ((PAN_PARAM)24U) 
#define PAN_PARAM_U_CAT_ERROR                              ((PAN_PARAM)25U) 
#define PAN_PARAM_U_SI_REPETITION_ERROR                    ((PAN_PARAM)26U) 
#define PAN_PARAM_B_SDT_ACTUAL_ERROR                       ((PAN_PARAM)27U) 
#define PAN_PARAM_B_EIT_ACTUAL_ERROR                       ((PAN_PARAM)28U) 
#define PAN_PARAM_B_RST_ERROR                              ((PAN_PARAM)29U) 
#define PAN_PARAM_U_TDT_ERROR                              ((PAN_PARAM)30U) 
#define PAN_PARAM_U_ERROR_CODE                             ((PAN_PARAM)31U) /* VODAFONE */
#define PAN_PARAM_S_NDS_KEY_NUMBER                         ((PAN_PARAM)32U) /* ??? What's that? Vodafone specific? CA? */
#define PAN_PARAM_U_CONTINUITY_COUNT_ERROR_CURRENT         ((PAN_PARAM)33U) /* ??? Video decoder ? */
#define PAN_PARAM_U_CPU_LOAD_CURRENT                       ((PAN_PARAM)34U) /* ??? I think not in use */
#define PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT           ((PAN_PARAM)35U) 
#define PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT           ((PAN_PARAM)36U) 

/* Vodafone event params */

#define PAN_PARAM_S_EVENT_DESC_FAILED_FIRMWARE_UPDATE      ((PAN_PARAM)37U) 
#define PAN_PARAM_S_EVENT_DESC_DNS_FAILURE                 ((PAN_PARAM)38U) 
#define PAN_PARAM_S_EVENT_DESC_CA_ERROR                    ((PAN_PARAM)39U) 
#define PAN_PARAM_S_EVENT_DESC_EPG_GENERATION              ((PAN_PARAM)40U) 
#define PAN_PARAM_S_EVENT_DESC_FAILED_RECORDING            ((PAN_PARAM)41U) 
#define PAN_PARAM_S_EVENT_DESC_VOD_PORTAL_DISPLAY_FAILURE  ((PAN_PARAM)42U) 
#define PAN_PARAM_S_EVENT_DESC_NTP_FAILURE                 ((PAN_PARAM)43U) 
#define PAN_PARAM_S_EVENT_DESC_WRONG_PIN                   ((PAN_PARAM)44U) 
#define PAN_PARAM_S_EVENT_DESC_FAILED_TRAXIS_CONN          ((PAN_PARAM)45U) 
#define PAN_PARAM_S_EVENT_DESC_VOD_DOWNLOAD_FAILURE        ((PAN_PARAM)46U) 
#define PAN_PARAM_S_EVENT_DESC_VOD_PLAYBACK_FAILURE        ((PAN_PARAM)47U) 
#define PAN_PARAM_S_EVENT_DESC_NO_TV_STREAM                ((PAN_PARAM)48U) 
#define PAN_PARAM_S_EVENT_DESC_SCANNING                    ((PAN_PARAM)49U) 
#define PAN_PARAM_S_EVENT_DESC_MAINTENANCE                 ((PAN_PARAM)50U) 
#define PAN_PARAM_S_EVENT_DESC_TIME                        ((PAN_PARAM)51U) 
#define PAN_PARAM_S_EVENT_DESC_FIRST_INSTALLATION          ((PAN_PARAM)52U) 
#define PAN_PARAM_S_EVENT_DESC_TIC_ENTRY                   ((PAN_PARAM)53U) 
#define PAN_PARAM_S_EVENT_DESC_CHANNEL_MAP_PROFILE         ((PAN_PARAM)54U) 
#define PAN_PARAM_S_EVENT_DESC_CABLE_MAPPING               ((PAN_PARAM)55U) 
#define PAN_PARAM_S_EVENT_DESC_STANDBY                     ((PAN_PARAM)56U) 
#define PAN_PARAM_S_EVENT_DESC_SKYD_ACTIVATION             ((PAN_PARAM)57U) 
#define PAN_PARAM_S_EVENT_DESC_SKYD_SERVICE_ACCESS_TROUBLE ((PAN_PARAM)58U) 
#define PAN_PARAM_S_EVENT_DESC_SKYD_FAILED_PVR_PLAYBACK    ((PAN_PARAM)59U) 

/* error codes that should be reported for PAN_PARAM_U_ERROR_CODE */
/* OK / No error */
#define PAN_PARAM_ERR_UNDEF                                     (0U)
/* Failure (general) */
#define PAN_PARAM_ERR_GENERAL_FAILURE                           (1U)
/* Ping DNS failed */
#define PAN_PARAM_ERR_PING_DNS_FAILED                           (2U)
/* Resolve middleware server DNS failed */
#define PAN_PARAM_ERR_CANNOT_RESOLVE_MW_SERVER                                  (3U)
/* Ping nds.tv.vodafone.de failed */
#define PAN_PARAM_ERR_PING_NDS_FAILED                           (4U)
/* Resolve nds1.tv.Vodafone.de and nds2.tv.Vodafone.de failed */
#define PAN_PARAM_ERR_CANNOT_RESOLVE_NDS1_NDS2                                  (5U)
/* Ping active NDS server failed */
#define PAN_PARAM_ERR_PING_ACTIVE_NDS_SRV_FAILED        (6U)
/* HTTP request to middleware server failed */
#define PAN_PARAM_ERR_HTTP_REQ_FAILED                           (7U)
/* Internal Error */
#define PAN_PARAM_ERR_INTERNAL                                          (8U)
/* Upgrade multicast stream not available */
#define PAN_PARAM_ERR_MCAST_STREAM_UNAVAILABLE          (9U)
/* Upgrade firmware signature is wrong */
#define PAN_PARAM_ERR_WRONG_FW_SIGNATURE                        (10U)
/* No video available */
#define PAN_PARAM_ERR_VIDEO_UNAVAILABLE                         (11U)
/* Ethernet link at 10Mbps instead of 100Mbps */
#define PAN_PARAM_ERR_ETH_10MBPS                                        (12U)

/* Generic Params  - grouped by objects */

/* Audio */
#define PAN_PARAM_U_AUDIO_DEC_ERR_COUNT                    ((PAN_PARAM)60U) 
#define PAN_PARAM_U_AUDIO_DEC_BUFFER_LEVEL                 ((PAN_PARAM)61U) 
#define PAN_PARAM_B_AUDIO_DOLBY_HDMI                       ((PAN_PARAM)62U) 
#define PAN_PARAM_B_AUDIO_DOLBY_SPDIF                      ((PAN_PARAM)63U) 
#define PAN_PARAM_B_AUDIO_PRESENCE                         ((PAN_PARAM)64U) 
#define PAN_PARAM_S_AUDIO_OUTPUT_TYPE                      ((PAN_PARAM)65U) 

/* EPG */
#define PAN_PARAM_U_EPG_DATA_NUMBER_OF_DAYS                ((PAN_PARAM)66U) 
#define PAN_PARAM_U_EPG_DATA_NUMBER_OF_SERVICES            ((PAN_PARAM)67U) 
#define PAN_PARAM_D_EPG_DATA_TEST_DATE                     ((PAN_PARAM)68U) 
#define PAN_PARAM_S_EPG_STATUS                             ((PAN_PARAM)69U) 
#define PAN_PARAM_D_EPG_TEST_DATE                          ((PAN_PARAM)70U) 
#define PAN_PARAM_S_EPG_DataAvailability                   ((PAN_PARAM)71U) 
#define PAN_PARAM_U_EPG_DataVersion                        ((PAN_PARAM)72U) 

/* HDCP */
#define PAN_PARAM_S_HDCP_STATUS                            ((PAN_PARAM)73U) 

/* HDD - multi instance */
#define PAN_PARAM_B_HDD_i_ERR_COUNT                        ((PAN_PARAM)74U) 
#define PAN_PARAM_U_HDD_i_FREE_SPACE                       ((PAN_PARAM)75U) 
#define PAN_PARAM_U_HDD_i_USED_SPACE                       ((PAN_PARAM)76U) 
#define PAN_PARAM_I_HDD_i_TEMPERATURE                      ((PAN_PARAM)77U) 
#define PAN_PARAM_S_HDD_i_VENDOR_MODEL                     ((PAN_PARAM)78U) 
#define PAN_PARAM_S_HDD_i_SERIAL_NUMBER                    ((PAN_PARAM)79U) 
#define PAN_PARAM_S_HDD_EXPECTED_VENDOR_MODEL              ((PAN_PARAM)80U) 
#define PAN_PARAM_S_HDD_EXPECTED_SERIAL_NUMBER             ((PAN_PARAM)81U) 

#define PAN_PARAM_B_INTERNAL_HDD_CONNECTED                 ((PAN_PARAM)82U) 

/* HDMI */
#define PAN_PARAM_S_HDMI_CURRENT_RESOLUTION                ((PAN_PARAM)83U) 
#define PAN_PARAM_S_HDMI_MANUFACTURER                      ((PAN_PARAM)84U) 
#define PAN_PARAM_S_HDMI_MODEL                             ((PAN_PARAM)85U) 
#define PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODE_i_TYPE       ((PAN_PARAM)86U) 
#define PAN_PARAM_S_HDMI_SUPPORTED_VIDEO_MODE_i_TYPE       ((PAN_PARAM)87U) 

/* General Info */
#define PAN_PARAM_I_INFO_FAN_SPEED                         ((PAN_PARAM)88U) 
#define PAN_PARAM_D_INFO_LAST_SW_UPDATE                    ((PAN_PARAM)89U) 
#define PAN_PARAM_B_INFO_PROGRAM_GUIDE_ENTITLED            ((PAN_PARAM)90U) 
#define PAN_PARAM_D_INFO_PROGRAM_GUIDE_LAST_UPDATE         ((PAN_PARAM)91U) 
#define PAN_PARAM_B_INFO_START_CHANNEL_ON                  ((PAN_PARAM)92U) 
#define PAN_PARAM_I_INFO_STB_TEMPERATURE                   ((PAN_PARAM)93U) 
#define PAN_PARAM_S_INFO_MODEL_NAME                        ((PAN_PARAM)94U) 
#define PAN_PARAM_S_INFO_SERIAL_NUMBER                     ((PAN_PARAM)95U) 
#define PAN_PARAM_S_INFO_SW_VERSION                        ((PAN_PARAM)96U) 
#define PAN_PARAM_S_INFO_HW_VERSION                        ((PAN_PARAM)97U) 
#define PAN_PARAM_S_INFO_MANUFACTURER                      ((PAN_PARAM)98U) 
#define PAN_PARAM_S_INFO_MANUFACTURER_OUI                  ((PAN_PARAM)99U) 
#define PAN_PARAM_S_INFO_PRODUCT_CLASS                     ((PAN_PARAM)100U) 
#define PAN_PARAM_S_INFO_ADDITIONAL_HW_VERSION             ((PAN_PARAM)101U) 
#define PAN_PARAM_U_INFO_UP_TIME                           ((PAN_PARAM)102U) 
#define PAN_PARAM_U_INFO_CPU_USAGE                         ((PAN_PARAM)103U) 
#define PAN_PARAM_U_INFO_MEM_USAGE                         ((PAN_PARAM)104U) 
#define PAN_PARAM_B_INFO_IN_STANDBY                        ((PAN_PARAM)105U) 

/* W/LAN */
/* Active interface */
#define PAN_PARAM_B_ACTIVE_LAN_AVAILABLE                   ((PAN_PARAM)106U) 
#define PAN_PARAM_U_ACTIVE_LAN_BYTES_RECEIVED              ((PAN_PARAM)107U) 
#define PAN_PARAM_U_ACTIVE_LAN_BYTES_SENT                  ((PAN_PARAM)108U) 
#define PAN_PARAM_S_ACTIVE_LAN_DEFAULT_GATEWAY             ((PAN_PARAM)109U) 
#define PAN_PARAM_S_ACTIVE_LAN_DNS                         ((PAN_PARAM)110U) 
#define PAN_PARAM_S_ACTIVE_LAN_IP                          ((PAN_PARAM)111U) 
#define PAN_PARAM_S_ACTIVE_LAN_MAC_ADDRESS                 ((PAN_PARAM)112U) 
#define PAN_PARAM_S_ACTIVE_LAN_NETMASK                     ((PAN_PARAM)113U) 
#define PAN_PARAM_U_ACTIVE_LAN_PACKETS_RECEIVED            ((PAN_PARAM)114U) 
#define PAN_PARAM_U_ACTIVE_LAN_PACKETS_SENT                ((PAN_PARAM)115U) 
#define PAN_PARAM_U_ACTIVE_LAN_UP_TIME                     ((PAN_PARAM)116U) 
#define PAN_PARAM_D_ACTIVE_LAN_DHCP_LEASE_OBTAINED         ((PAN_PARAM)117U) 
#define PAN_PARAM_D_ACTIVE_LAN_DHCP_LEASE_EXPIRES          ((PAN_PARAM)118U) 

/* For wired LAN device */
#define PAN_PARAM_S_LAN_DEV_MAC_ADDRESS                    ((PAN_PARAM)119U) 
#define PAN_PARAM_S_LAN_DEV_IP                             ((PAN_PARAM)120U) 

/* WLAN */
#define PAN_PARAM_S_WLAN_ENCRYPTION                        ((PAN_PARAM)121U) 
#define PAN_PARAM_U_WLAN_SIGNAL_STRENGTH                   ((PAN_PARAM)122U) 
#define PAN_PARAM_S_WLAN_SSID                              ((PAN_PARAM)123U) 
#define PAN_PARAM_S_WLAN_MAC_ADDRESS                       ((PAN_PARAM)124U) 
#define PAN_PARAM_S_WLAN_IP                                ((PAN_PARAM)125U) 

/* Network Info */

/* tuner types */
#define PAN_PARAM_TUNER_TYPE_CABLE      (1U)
#define PAN_PARAM_TUNER_TYPE_SATELLITE  (2U)
#define PAN_PARAM_TUNER_TYPE_OTHER      (3U)

#define PAN_PARAM_S_NETWORK_INFO_ID                        ((PAN_PARAM)126U) 
#define PAN_PARAM_D_NETWORK_INFO_LAST_SCAN                 ((PAN_PARAM)127U) 
#define PAN_PARAM_U_NETWORK_INFO_RADIO_CHANNELS_NUM        ((PAN_PARAM)128U) 
#define PAN_PARAM_S_NETWORK_INFO_SERVICE_GROUP_ID          ((PAN_PARAM)129U) 
#define PAN_PARAM_U_NETWORK_INFO_TUNER_i_BER               ((PAN_PARAM)130U) 
#define PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY         ((PAN_PARAM)131U) 
#define PAN_PARAM_S_NETWORK_INFO_TUNER_i_MODULATION        ((PAN_PARAM)132U) 
#define PAN_PARAM_I_NETWORK_INFO_TUNER_i_SIGNAL_STRENGTH   ((PAN_PARAM)133U) 
#define PAN_PARAM_I_NETWORK_INFO_TUNER_i_SNR               ((PAN_PARAM)134U) /* signal to noise ratio */
#define PAN_PARAM_I_NETWORK_INFO_TUNER_i_TYPE              ((PAN_PARAM)135U) /* either of the PAN_PARAM_TUNER_TYPE_* listed above */
#define PAN_PARAM_U_NETWORK_INFO_TV_CHANNELS_NUM           ((PAN_PARAM)136U) 
#define PAN_PARAM_U_NETWORK_INFO_VOD_FREQUENCY_i_BER       ((PAN_PARAM)137U) 
#define PAN_PARAM_U_NETWORK_INFO_VOD_FREQUENCY_i_FREQUENCY ((PAN_PARAM)138U) 
#define PAN_PARAM_S_NETWORK_INFO_VOD_FREQUENCY_i_MODULATION ((PAN_PARAM)139U) 
#define PAN_PARAM_I_NETWORK_INFO_VOD_FREQUENCY_i_SIGNAL_LEVEL ((PAN_PARAM)140U) 
#define PAN_PARAM_I_NETWORK_INFO_VOD_FREQUENCY_NUM_ENTRIES ((PAN_PARAM)141U) 

#define PAN_PARAM_B_NETWORK_SERVICES_APP_AVAILABLE         ((PAN_PARAM)142U) 
#define PAN_PARAM_B_NETWORK_SERVICES_APP_RESOLVED          ((PAN_PARAM)143U) 
#define PAN_PARAM_B_NETWORK_SERVICES_DNS_AVAILABLE         ((PAN_PARAM)144U) 
#define PAN_PARAM_B_NETWORK_SERVICES_SRM_AVAILABLE         ((PAN_PARAM)145U) 
#define PAN_PARAM_B_NETWORK_SERVICES_SRM_RESOLVED          ((PAN_PARAM)146U) 
#define PAN_PARAM_S_NETWORK_SERVICES_NTP_SERVER_IP         ((PAN_PARAM)147U) 
#define PAN_PARAM_D_NETWORK_SERVICES_TEST_DATE             ((PAN_PARAM)148U) 

/* Settings */
#define PAN_PARAM_S_SETTINGS_ASPECT_RATIO                  ((PAN_PARAM)149U) 
#define PAN_PARAM_U_SETTINGS_AUDIO_VOLUME                  ((PAN_PARAM)150U) 
#define PAN_PARAM_B_SETTINGS_AV_SWITCHING_ON               ((PAN_PARAM)151U) 
#define PAN_PARAM_U_SETTINGS_BANNER_TIMEOUT                ((PAN_PARAM)152U) 
#define PAN_PARAM_S_SETTINGS_CHANNEL                       ((PAN_PARAM)153U) 
#define PAN_PARAM_B_SETTINGS_ENTITLED_CHANNELS_ONLY        ((PAN_PARAM)154U) 
#define PAN_PARAM_S_SETTINGS_LANGUAGE_CHOICE               ((PAN_PARAM)155U) 
#define PAN_PARAM_U_SETTINGS_OSD_TRANSPARENCY              ((PAN_PARAM)156U) 
#define PAN_PARAM_B_SETTINGS_SCART_PRESENCE_ON             ((PAN_PARAM)157U) 
#define PAN_PARAM_S_SETTINGS_SCART_TV_FORMAT               ((PAN_PARAM)158U) 
#define PAN_PARAM_S_SETTINGS_SCART_VCR_FORMAT              ((PAN_PARAM)159U) 
#define PAN_PARAM_B_SETTINGS_SUBTITLES_ON                  ((PAN_PARAM)160U) 
#define PAN_PARAM_S_SETTINGS_HDMI_RESOLUTION               ((PAN_PARAM)161U) 
#define PAN_PARAM_S_SETTINGS_HDMI_AUDIO_MODE               ((PAN_PARAM)162U) 
#define PAN_PARAM_S_SETTINGS_SPDIF_AUDIO_MODE              ((PAN_PARAM)163U) 
#define PAN_PARAM_S_SETTINGS_POWER_SAVING_MODE             ((PAN_PARAM)164U) 
#define PAN_PARAM_S_SETTINGS_POWER_SAVING_AUTO_OFF         ((PAN_PARAM)165U) 

/* Smart Card ans CA */
#define PAN_PARAM_S_SMARTCARD_CA_PROJ_NAME                 ((PAN_PARAM)166U) 
#define PAN_PARAM_S_SMARTCARD_CA_VERSION                   ((PAN_PARAM)167U) 
#define PAN_PARAM_S_SMARTCARD_CA_NUID                      ((PAN_PARAM)168U) 
#define PAN_PARAM_S_SMARTCARD_CA_SERIAL_NUMBER             ((PAN_PARAM)169U) 
#define PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER                ((PAN_PARAM)170U) 
#define PAN_PARAM_S_SMARTCARD_STATUS                       ((PAN_PARAM)171U) 
#define PAN_PARAM_S_SMARTCARD_VERSION                      ((PAN_PARAM)172U) 

/* Functionality tests */
#define PAN_PARAM_I_TEST_IP_SPEED_RESULT                   ((PAN_PARAM)173U) 
#define PAN_PARAM_D_TEST_SIGNAL_STANDARD_DATE              ((PAN_PARAM)174U) 
#define PAN_PARAM_I_TEST_SIGNAL_STANDARD_NUM_ENTRIES       ((PAN_PARAM)175U) 
#define PAN_PARAM_U_TEST_SIGNAL_STANDARD_LOG_i_BER         ((PAN_PARAM)176U) 
#define PAN_PARAM_U_TEST_SIGNAL_STANDARD_LOG_i_FREQUENCY   ((PAN_PARAM)177U) 
#define PAN_PARAM_S_TEST_SIGNAL_STANDARD_LOG_i_MODULATION  ((PAN_PARAM)178U) 
#define PAN_PARAM_I_TEST_SIGNAL_STANDARD_LOG_i_SIGNAL_STRENGTH ((PAN_PARAM)179U) 
#define PAN_PARAM_D_TEST_SIGNAL_ADVANCED_DATE              ((PAN_PARAM)180U) 
#define PAN_PARAM_I_TEST_SIGNAL_ADVANCED_NUM_ENTRIES       ((PAN_PARAM)181U) 
#define PAN_PARAM_U_TEST_SIGNAL_ADVANCED_LOG_i_BER         ((PAN_PARAM)182U) 
#define PAN_PARAM_U_TEST_SIGNAL_ADVANCED_LOG_i_FREQUENCY   ((PAN_PARAM)183U) 
#define PAN_PARAM_S_TEST_SIGNAL_ADVANCED_LOG_i_MODULATION  ((PAN_PARAM)184U) 
#define PAN_PARAM_I_TEST_SIGNAL_ADVANCED_LOG_i_SIGNAL_STRENGTH ((PAN_PARAM)185U) 

/* USB */
#define PAN_PARAM_S_USB_i_DEVICE_ID                        ((PAN_PARAM)186U) 
#define PAN_PARAM_S_USB_i_STATUS                           ((PAN_PARAM)187U) 
#define PAN_PARAM_S_USB_i_VENDOR_ID                        ((PAN_PARAM)188U) 

/* Video Decoder */
#define PAN_PARAM_U_VIDEO_DEC_AV_SYNC_ERR_COUNT            ((PAN_PARAM)189U) 
#define PAN_PARAM_U_VIDEO_DEC_DECODE_ERR_COUNT             ((PAN_PARAM)190U) 
#define PAN_PARAM_B_VIDEO_DEC_ON                           ((PAN_PARAM)191U) 
#define PAN_PARAM_U_VIDEO_DEC_FPS                          ((PAN_PARAM)192U) 
#define PAN_PARAM_U_VIDEO_DEC_BUFFER_LEVEL                 ((PAN_PARAM)193U) 

/* Hybrid Diagnostics */
#define PAN_PARAM_S_LAST_EMM_TRIGGERED_CMD                 ((PAN_PARAM)194U) 
#define PAN_PARAM_D_LAST_EMM_TRIGGERED_CMD_TIMESTAMP       ((PAN_PARAM)195U) 

/* SkyD Specific Parameters */
#define PAN_PARAM_S_SKYD_SERIAL_NUMBER                     ((PAN_PARAM)196U) 
#define PAN_PARAM_I_SKYD_SMARTCARD_STAT                    ((PAN_PARAM)197U) 
#define PAN_PARAM_I_SKYD_NB_CHANNELS                       ((PAN_PARAM)198U) 
#define PAN_PARAM_I_SKYD_SERVICE_LIST_VERSION              ((PAN_PARAM)199U) 
#define PAN_PARAM_I_SKYD_SERVICE_ACCESS_LEVEL              ((PAN_PARAM)200U) 
#define PAN_PARAM_I_SKYD_PVR_ENTITLEMENT                   ((PAN_PARAM)201U) 

/*NEW WLAN PARAMS*/
#define PAN_PARAM_D_WLAN_MON_TEST_DATE                     ((PAN_PARAM)202U) 
#define PAN_PARAM_S_WLAN_MON_NETWORK_i_SSID                ((PAN_PARAM)203U) 
#define PAN_PARAM_S_WLAN_MON_NETWORK_i_BSSID               ((PAN_PARAM)204U) 
#define PAN_PARAM_S_WLAN_MON_NETWORK_i_ENCRYPTION_TYPE     ((PAN_PARAM)205U) 
#define PAN_PARAM_U_WLAN_MON_NETWORK_i_SIGNAL_STRENGTH     ((PAN_PARAM)206U) 
#define PAN_PARAM_U_WLAN_MON_NETWORK_i_CHANNEL_NUMBER      ((PAN_PARAM)207U) 
#define PAN_PARAM_B_WLAN_MON_NETWORK_i_WPS_SUPPORTED       ((PAN_PARAM)208U) 
/*END NEW WLAN PARAMS*/

/* PAN group parameters */
#define PAN_PARAM_S_PAN_Description                   ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x01U))
#define PAN_PARAM_E_PAN_DeviceStatus                  ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x02U))
#define PAN_PARAM_S_PAN_ProductClass                  ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x03U))
#define PAN_PARAM_U_PAN_UpTime                        ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x04U))
#define PAN_PARAM_S_PAN_ConnectionRequestPassword     ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x05U))
#define PAN_PARAM_S_PAN_ConnectionRequestURL          ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x06U))
#define PAN_PARAM_S_PAN_ConnectionRequestUsername     ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x07U))
#define PAN_PARAM_S_PAN_ParameterKey                  ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x08U))
#define PAN_PARAM_B_PAN_PeriodicInformEnable          ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x09U))
#define PAN_PARAM_U_PAN_PeriodicInformInterval        ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0aU))
#define PAN_PARAM_D_PAN_PeriodicInformTime            ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0bU))
#define PAN_PARAM_S_PAN_URL                           ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0cU))
#define PAN_PARAM_B_PAN_UpgradesManaged               ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0dU))
#define PAN_PARAM_S_PAN_DeviceSummary ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0eU))
#define PAN_PARAM_D_PAN_DummyTimestamp ((PAN_PARAM)(PAN_GROUP_MASK_PAN|0x0fU))

#define VIRTUAL_PARAM_D_SIGNAL_LOG_i_TUNER_i_TIMESTAMP	  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x01U))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY	  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x02U))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_STRENGTH ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x03U))
#define VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_QUALITY  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x04U))
#define VIRTUAL_PARAM_S_SIGNAL_LOG_i_TUNER_i_MODULATION	  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x05U))
#define VIRTUAL_PARAM_B_SIGNAL_LOG_i_IN_STANDBY		  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x06U))
#define VIRTUAL_PARAM_S_EMPTY_STR 			  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x07U))
#define VIRTUAL_PARAM_U_TIME_OVER_MAX_TEMP                ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x08U))
#define VIRTUAL_PARAM_U_HDD_FREE_SPACE                    ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x09U))

#define VIRTUAL_PARAM_U_DUMMY_VOD_FREQUENCY_i		  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x0aU))
#define VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_STANDARD_i      ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x0bU))
#define VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_ADVANCED_i	  ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x0cU))

#define PAN_PARAM_S_PROJ_Username                      ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x0eU))
#define PAN_PARAM_S_PROJ_Password                      ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x0fU))
#define PAN_PARAM_S_INFO_ADDITIONAL_SW_VERSION        ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x10U))
#define PAN_PARAM_S_INFO_ENABLED_OPTIONS              ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x11U))
#define PAN_PARAM_S_PROJ_ProvisioningCode              ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x12U))

/*NEW SignalMonitoring params*/
#define PAN_PARAM_U_MON_SignalLoggingInterval         ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x13U))
#define PAN_PARAM_U_MON_SignalLogFallbackDuration     ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x14U))
#define PAN_PARAM_U_MON_SignalRFLogFullCouner         ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x15U))
#define PAN_PARAM_D_MON_LogIntervalEndDate            ((PAN_PARAM)(PAN_GROUP_MASK_PROJ|0x16U))
/*END NEW signal monitoring params*/

#define PANDB_SAMPLER_TUNER   1U
#define PANDB_SAMPLER_HD      2U



/* dummy value */
#define PAN_PARAM_I_LAST                                   ((PAN_PARAM)209U) 


typedef struct PAN_GROUP_NAME_TAG{
	PAN_GROUP_t group;
	const char* name;
} PAN_GROUP_NAME_t;
extern PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST];


#endif /* #ifndef PAN_PARAMS_H */



