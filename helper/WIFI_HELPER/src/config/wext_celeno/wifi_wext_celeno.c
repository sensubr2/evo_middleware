/**
*   @file wifi_wext.c
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*
* -----------------------------------------------------------------------------------------
*
*   This file is part of Wifi Configuration driver for Wireless extensions(wext) module.
*   Wifi Configuration driver for wext module consists of wifi_wext.c, wifi_wext.h, wifi_wext_sm.c and wifi_wext_sm.h
*
*   This module provides the functionality to configure the wireless interface using the standard wirless extensions supporting version 22.
*   wext does not support private ioctls. 
*   
*   This module provides a initialize function, wifi_wext_initialize which returns the WifiConfigOps structure filling all the 
*   necessary WifiConfigOps function pointers.
*
*   Note on WifiConfigOps structure can be found in wifi_manager.h
*  
*   This module also implements the second part of Wifi Configuration driver Connect state machine in wifi_wext_sm.c and wifi_wext_sm.h
*   Please see the wifi_connect_sm.c and wifi_connect_sm.h for more information on Connect state machine.
*
*   This module does not create any threads, instead it relies on the wifi manager thread for scanning of A.Ps and connecting to the A.P
*   
*/


#include "wifi_wext_celeno.h"
#include "wifi_handler.h"
#include "wifi_manager.h"
#include "wifi_eapol.h"
#include "wifi_pae.h"
#include "wifi_supp_sm.h"
#include "wifi_ie.h"
#include "wifi_poll_handler.h"
#include "wifi_wext_celeno_sm.h"
#include "wifi_connect_sm.h"
#include "wifi_supp_pae_sm.h"
#include "wifi_timer.h"
#include "wifi_event_manager.h"

#include <pthread.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C"  
{
#endif

/* Country Region definition : 2.4GHz CountryRegion {0~7} */
#define WIFI_REGION_0_BG_BAND           (0) /* 1~11     Channels */
#define WIFI_REGION_1_BG_BAND           (1)	/* 1~13     Channels */
#define WIFI_REGION_2_BG_BAND           (2)	/* 10~11    Channels */
#define WIFI_REGION_3_BG_BAND           (3)	/* 10~13    Channels */
#define WIFI_REGION_4_BG_BAND           (4)	/* 14       Channel */
#define WIFI_REGION_5_BG_BAND           (5)	/* 1~14     Channels */
#define WIFI_REGION_6_BG_BAND           (6)	/* 3~9      Channels */
#define WIFI_REGION_7_BG_BAND           (7)	/* 5~13     Channels */

/* Country Region definition : 5GHz CountryRegionABand {0~11} */
#define WIFI_REGION_0_A_BAND            (0)	/* 36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165 */
#define WIFI_REGION_1_A_BAND            (1)	/* 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140 */
#define WIFI_REGION_2_A_BAND            (2)	/* 36, 40, 44, 48, 52, 56, 60, 64 */
#define WIFI_REGION_3_A_BAND            (3)	/* 52, 56, 60, 64, 149, 153, 157, 161 */
#define WIFI_REGION_4_A_BAND            (4)	/* 149, 153, 157, 161, 165 */
#define WIFI_REGION_5_A_BAND            (5)	/* 149, 153, 157, 161 */
#define WIFI_REGION_6_A_BAND            (6)	/* 36, 40, 44, 48 */
#define WIFI_REGION_7_A_BAND            (7)	/* 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 149, 153, 157, 161, 165 */
#define WIFI_REGION_8_A_BAND            (8)	/* 52, 56, 60, 64 */
#define WIFI_REGION_9_A_BAND            (9)	/* 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 132, 136, 140, 149, 153, 157, 161, 165 */
#define WIFI_REGION_10_A_BAND           (10) /* 36, 40, 44, 48, 149, 153, 157, 161, 165 */
#define WIFI_REGION_11_A_BAND           (11) /* 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 149, 153, 157, 161 */
#define WIFI_REGION_A_BAND_NA           (255)/* 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 149, 153, 157, 161 */

#define IE_WPA                          0xdd
#define IE_WPA2                         0x30

#define CELENO_PRIV_WPA_KEY             0x8be2
#define CELENO_PRIV_CONN                0x8bf1
#define CELENO_PRIV_SET_VAR             0x8be2

#define CELENO_PRIV_GET_WPS_PIN_AP      0x8beb
#define CELENO_PRIV_SET_WPS_PIN_AP      0x8bf6
#define CELENO_PRIV_WPS_CMD             0x8bf4
#define CELENO_PRIV_WPS_PIN_CODE        0x8bf7

#define WIFI_CELENO_WPS_FIND_AP         1
#define WIFI_CELENO_WPS_SEND_CMDS       2
#define WIFI_CELENO_WPS_SET_AP          3
#define WIFI_CELENO_WPS_START_WPS       4
#define WIFI_CELENO_WPS_STARTED         5   

/**
*   @brief structure representing the point event
*/
typedef struct
{
    __u16 length; /**< length of the point data */
    __u16 flags;  /**< flags if any */
    void *pointer; /**< pointing to the data */
}XWifiWextPointEvent;

/**
*   @brief This structure is used to represent the Wireless event data.
*          Scanned data will be stored by the wext kernel drivers using this structure format
*/
typedef struct
{
    __u16 len; /**< length of the wireless event */
    __u16 cmd; /**< wireless command */

    /* event data */
    union 
    {
        union iwreq_data u;
        XWifiWextPointEvent event;
    }e;
}XWifiWirelessEvent;

typedef struct
{
    XWifiRegulatoryDomain   countryCode;
    uint8_t                 regionBG_band; /* 2.4GHz */
    uint8_t                 regionA_band;  /* 5GHz */
}XWifiWirelessCountryRegion;

const XWifiWirelessCountryRegion CountryRegionMapTable[] =  {
        {"AL", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Albania */                      {"DZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Algeria */
        {"AR", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Argentina */                    {"AM", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Armenia */
        {"AW", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Aruba */                        {"AU", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Australia */
        {"AT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Austria */                      {"AZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Azerbaijan */
        {"BH", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Bahrain */                      {"BD", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Bangladesh */
        {"BB", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Barbados */                     {"BY", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Belarus */
        {"BE", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Belgium */                      {"BZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Belize */
        {"BO", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Bolivia */                      {"BA", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Bosnia and Herzegovina */
        {"BR", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Brazil */                       {"BN", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Brunei Darussalam */
        {"BG", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Bulgaria */                     {"KH", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Cambodia */
        {"CA", WIFI_REGION_0_BG_BAND, WIFI_REGION_7_A_BAND}, /* Canada */                       {"CL", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Chile */
        {"CN", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* China */                        {"CO", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Colombia */
        {"CR", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Costa Rica */                   {"HR", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Croatia */
        {"CY", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Cyprus */                       {"CZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Czech Republic */
        {"DK", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Denmark */                      {"DO", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Dominican Republic */
        {"EC", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Ecuador */                      {"EG", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Egypt */
        {"SV", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* El Salvador */                  {"EE", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Estonia */
        {"FI", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Finland */                      {"FR", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* France */
        {"GE", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Georgia */                      {"DE", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Germany */
        {"GR", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Greece */                       {"GL", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Greenland */
        {"GD", WIFI_REGION_0_BG_BAND, WIFI_REGION_7_A_BAND}, /* Grenada */                      {"GU", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Guam */
        {"GT", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Guatemala */                    {"HT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Haiti */
        {"HN", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Honduras */                     {"HK", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Hong Kong */
        {"HU", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Hungary */                      {"IS", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Iceland */
        {"IN", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* India */                        {"ID", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Indonesia */
        {"IR", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Iran, Islamic Republic of */    {"IE", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Ireland */
        {"IL", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Israel */                       {"IT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Italy */
        {"JM", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Jamaica */                      {"JP", WIFI_REGION_5_BG_BAND, WIFI_REGION_1_A_BAND}, /* Japan */	
        {"JO", WIFI_REGION_1_BG_BAND, WIFI_REGION_6_A_BAND}, /* Jordan */                       {"KZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Kazakhstan */
        {"KE", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Kenya */                        {"KP", WIFI_REGION_1_BG_BAND, WIFI_REGION_11_A_BAND},/* Korea, Democratic People's Republic of */
        {"KR", WIFI_REGION_1_BG_BAND, WIFI_REGION_11_A_BAND},/* Korea, Republic of */           {"KW", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Kuwait */			
        {"LV", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Latvia */                       {"LB", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Lebanon */			
        {"LI", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Liechtenstein */                {"LT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Lithuania */			
        {"LU", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Luxembourg */                   {"MO", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Macao */			
        {"MK", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Macedonia, Republic of */		{"MY", WIFI_REGION_1_BG_BAND, WIFI_REGION_3_A_BAND /*16*/}, /* Malaysia */			
        {"MT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Malta */			            {"MX", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Mexico */			
        {"MC", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Monaco */	                    {"MA", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Morocco */			
        {"NP", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Nepal */	                    {"NL", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Netherlands */			
        {"AN", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Netherlands Antilles */			{"NZ", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* New Zealand */			
        {"NO", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Norway */			            {"OM", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Oman */		
        {"PK", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Pakistan */		                {"PA", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Panama */	
        {"PG", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Papua New Guinea */	            {"PE", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Peru */			
        {"PH", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Philippines */		            {"PL", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Poland */			
        {"PT", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Portuga l*/			            {"PR", WIFI_REGION_0_BG_BAND, WIFI_REGION_0_A_BAND}, /* Puerto Rico */			
        {"QA", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Qatar */			            {"RO", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Romania */			
        {"RU", WIFI_REGION_1_BG_BAND, WIFI_REGION_4_A_BAND}, /* Russian Federation */			{"BL", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Saint Barth'elemy */			
        {"SA", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Saudi Arabia */			        {"SG", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Singapore */			
        {"SK", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Slovakia */			            {"SI", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Slovenia */					
        {"ZA", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* South Africa */					{"ES", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Spain */				
        {"LK", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Sri Lanka */				    {"SE", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Sweden */					
        {"CH", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Switzerland */					{"SY", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Syrian Arab Republic */					
        {"TW", WIFI_REGION_0_BG_BAND, WIFI_REGION_3_A_BAND}, /* Taiwan */			            {"TH", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Thailand */					
        {"TT", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Trinidad and Tobago */			{"TN", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Tunisia */				
        {"TR", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Turkey */					    {"UA", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Ukraine */					
        {"AE", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* United Arab Emirates */			{"GB", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* United Kingdom */			
        {"US", WIFI_REGION_0_BG_BAND, WIFI_REGION_9_A_BAND}, /* United States */			    {"UY", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Uruguay */					
        {"UZ", WIFI_REGION_0_BG_BAND, WIFI_REGION_7_A_BAND}, /* Uzbekistan */				    {"VE", WIFI_REGION_1_BG_BAND, WIFI_REGION_5_A_BAND}, /* Venezuela */				
        {"VN", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Viet Nam */					    {"YE", WIFI_REGION_1_BG_BAND, WIFI_REGION_2_A_BAND}, /* Yemen */					
        {"ZW", WIFI_REGION_1_BG_BAND, WIFI_REGION_A_BAND_NA},/* Zimbabwe */	                    {"EU", WIFI_REGION_1_BG_BAND, WIFI_REGION_6_A_BAND}, /* Europe */
        {"NA", WIFI_REGION_0_BG_BAND, WIFI_REGION_10_A_BAND},/* North America */                {"WO", WIFI_REGION_1_BG_BAND, WIFI_REGION_10_A_BAND},/* World Wide */
        {"AF", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Afghanistan */                  {"TD", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Chad */
        {"DJ", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Djibouti */                     {"IQ", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Iraq */                     
        {"LY", WIFI_REGION_1_BG_BAND, WIFI_REGION_1_A_BAND}, /* Libya */                        {"MR", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Mauritania */
        {"PS", WIFI_REGION_1_BG_BAND, WIFI_REGION_0_A_BAND}, /* Palestine */                    {"SO", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Somalia */
        {"SS", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* South Sudan */                  {"SD", WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}, /* Sudan */
        {""  , WIFI_REGION_1_BG_BAND, WIFI_REGION_7_A_BAND}  /* End */	
    };

/**
*   @brief structure to store the wireless extension private data.
*/
typedef struct 
{
    int sockFd;     /**< socket fd, which will be used in the ioctl calls */
    XWifiIfName ifName; /**< interface name */
    int wextVersion;    /**< wireless extension version supported by the kernel */
    
}WifiWExtData;


static int wifiCelenoWPSState;
static XWifiSSID  wpsPINAP;

static struct iw_range iwRangeInfo = { 0 };

/**
*   @brief Wireless extension private data. This will be filled when wifi_wext_initialize is called
*/
static WifiWExtData wextData;

static pthread_mutex_t wext_celeno_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
*   @brief static function declarations
*/
static void     ascii_to_hex        (char *source, char *dest);
static int32_t  Is_hexAsciiBuffer   (char *source, uint32_t len);
static void     hex_to_ascii        (char *source, char *dest, int srcLength);

static int32_t  wifi_wext_get_interface_capabilities(const XWifiIfName ifName, XWifiCapabilities * const capabilites);
static int      wifi_wext_ioctl                 (int sockFd,const XWifiIfName ifName, int ioctlId,struct iwreq *iwreq);
static int32_t  wifi_wext_start_scan            (const XWifiIfName ifName, uint8_t  band);
static int32_t  wifi_wext_get_scan_results      (const XWifiIfName ifName);
static int32_t  wifi_wext_extract_scan_results  (unsigned char *scanResults,int length,const XWifiIfName ifName);
static int32_t  wifi_wext_abort_scan            (const XWifiIfName ifName);
static int32_t  wifi_wext_connect               (const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption);
static int32_t  wifi_wext_disconnect            (const XWifiIfName ifName);
static int32_t  wifi_wext_power_control         (const XWifiIfName ifName,const uint32_t powerState);
static int32_t  wifi_wext_configure_interface   (const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig);

static int32_t  wifi_wext_start_wps             (const XWifiIfName ifName,const XWifiRegisterEx *registerInfo);
static int32_t  wifi_wext_stop_wps              (const XWifiIfName ifName);
static int32_t  wifi_wext_wps_completed         (const XWifiIfName ifName);
static int32_t  wifi_wext_wps_gen_pin_code      (const XWifiIfName ifName, XWifiDevicePwd * const devicePwd);
static int32_t  wifi_wext_wps_get_cred          (const XWifiIfName ifName, XWifiCredentials * const credentials);
static void     wifi_wext_get_connected_ap_bssid(const char *ifName);
static int      wifi_is_celeno_device           (const XWifiIfName ifName);

/* As per WiFiHelper ICD spec v5.0, added functionality to request diagnostic information from the wireless network interface */
static int32_t  wifi_wext_get_diagnostic_caps   (const XWifiIfName ifName, uint32_t * const diagnosticTypes);
static int32_t  wifi_wext_get_diagnostic        (const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData);

static bool     hasPointData                    (unsigned int cmd);
static int      wifi_wext_set_ssid              (const XWifiIfName ifName, XWifiSSID ssid, int length);
static void     wifi_wext_timer_expired         (const char *ifName,int timerId);
static uint8_t  wifi_wext_is_associated_with_ap (char *interfaceName);
static int      wifi_wext_wps_completed         (const XWifiIfName ifName);
static int32_t  wifi_wext_iwpriv_get_command    (const XWifiIfName ifName, char * pcommand, uint32_t len);
static int32_t  wifi_wext_iwpriv_set_command    (const XWifiIfName ifName, char * pcommand, uint32_t len);
static int      extract_ies                     (XWifiWirelessEvent *eventBuf,XWifiEncryption *encryption,int *iIndex);

/**
*   @brief WifiConfigOps structure implemented by the wext.
*          wifiWextOps object will be returned when the wifi_wext_initialize is called.
*          Please see the WifiConfigOps structure in wifi_manager.h
*/
static WifiConfigOps wifiCelenoWextOps = 
{
    .configName = "CELENO_WIFI",
    .probe = wifi_is_celeno_device,
    .get_interface_capabilities = wifi_wext_get_interface_capabilities,
    .interface_configure = wifi_wext_configure_interface,
    .start_scan = wifi_wext_start_scan,
    .get_scan_results = wifi_wext_get_scan_results,
    .abort_scan = wifi_wext_abort_scan,
    .connect = wifi_wext_connect,
    .disconnect = wifi_wext_disconnect,
    .power_control = wifi_wext_power_control,
    .install_wps_keys = NULL,
    .set_port_authorized = NULL,
    .bSupplicantRequired = false,
	.initiate_wps_registration = wifi_wext_start_wps,
	.cancel_wps_registration = wifi_wext_stop_wps,
	.get_wps_credentials = wifi_wext_wps_get_cred,
	.generate_wps_pin = wifi_wext_wps_gen_pin_code,
	.carry_out_wps = wifi_wext_wps_completed,
	.get_diagnostics_caps = wifi_wext_get_diagnostic_caps,
	.get_diagnostic = wifi_wext_get_diagnostic
};

/**
*   @brief This function initializes the Wifi Configuration driver for Wireless extension (wext).
*/
WifiConfigOps *wifi_wext_celeno_initialize(int priority)
{
    WIFIH_ENTER();
    int sockFd;
    WifiConfigOps *wifiOps = NULL; /* initialize to NULL, so that if any thing goes wrong, NULL is returned  */
    
    
    do
    {
        /* initialize the poll handler module timeout to 10 milliseconds */
        wifi_poll_init(10);
        
        /*create a socket */
        sockFd = socket(PF_INET,SOCK_DGRAM,0);

        if(sockFd < 0)
        {
            /* socket creation failed. Return NULL */
            E_CND_BREAK((sockFd));
        }
        
        
        /*socket created successfully */
        wextData.sockFd = sockFd;

        /* store the wifiWextOps to be returned */
        wifiOps = &wifiCelenoWextOps;

    }while(0);
    
    
    WIFIH_EXIT_VOID();
    return wifiOps;
}

/**
*   @brief This function is called when xwifi_terminate is called to clean up wext module
*          
*/
void wifi_wext_celeno_terminate(void)
{
    WIFIH_ENTER();

    /* close the wext socket */
    close(wextData.sockFd);
    WIFIH_EXIT_VOID();
}


static int wifi_is_celeno_device(const XWifiIfName ifName)
{
    int isCelenoDongle = 0;
    
    WIFIH_ENTER();

    /* for now just see the interface name starts with "ce" or not */
    if(!strncmp(ifName,"ce",2))
    {
        isCelenoDongle = 1;
    }

    WIFIH_EXIT((isCelenoDongle));
    return isCelenoDongle;
}

/**
*   @brief This function returns the wifi interface capabilities. This function is called when the 
*          client calls xwifi_get_capabilities
*
*   @param[in] ifName - name of the wireless interface whose capabilities has to be retrieved
*   @param[out] capabilities - out parameter in which interface capabilities are stored
*
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_get_interface_capabilities(const XWifiIfName ifName, XWifiCapabilities  * const capabilities)
{
    int32_t res = 0;
    struct iwreq wextReq;   
    char *ptr;
    int i;
    int len;
    bool bWPASupported = false; 
    WifiIfaceObject *ifaceObject;
    char buffer[sizeof(struct iw_range) * 2];
    struct iw_range *range;
    WifiTimer wifiTimer;
    WIFIH_ENTER();
    
    do
    {
     
        /* retreive the WifiIfaceObject for the ifName. If not present, then return failure */
        ifaceObject = getWifiInterfaceObject(ifName);

        E_CND_BREAK((!ifaceObject));
        
        /*Get WiFi standards */
        memset(&wextReq,0,sizeof(struct iwreq));
        res = wifi_wext_ioctl(wextData.sockFd,ifName,SIOCGIWNAME,&wextReq);
        E_CND_BREAK(res);


        WIFIH_INFO(("Protocol standard is : %s : length = %d\n",wextReq.u.name,strlen(wextReq.u.name)));
        ptr = strstr(wextReq.u.name,"802.11");

        /* 
            standard is returned as 802.11a/b/g/n.
            there could be a better way to retrieve the wifi standards. Need to look on it
        */
        capabilities->wifiStandards = 0;
        if(ptr != NULL)
        {
            ptr += 6;
            len = strlen(wextReq.u.name);
            for(i = ptr - wextReq.u.name; i < len; i++)
            {
                WIFIH_INFO(("i = %d : char = %c\n",i,*ptr));
                switch(*ptr++)
                {
                    case 'a':
                        WIFIH_INFO(("Protocol standard : XWIFI_STANDARD_802_11_A"));
                        capabilities->wifiStandards |= XWIFI_STANDARD_802_11_A;
                        break;
                        
                    case 'b':
                        WIFIH_INFO(("Protocol standard : XWIFI_STANDARD_802_11_b"));
                        capabilities->wifiStandards |= XWIFI_STANDARD_802_11_B;
                        break;
                        
                    case 'g':
                        WIFIH_INFO(("Protocol standard : XWIFI_STANDARD_802_11_G"));
                        capabilities->wifiStandards |= XWIFI_STANDARD_802_11_G;
                        break;

                    case 'n':
                        WIFIH_INFO(("Protocol standard : XWIFI_STANDARD_802_11_N"));
                        capabilities->wifiStandards |= XWIFI_STANDARD_802_11_N;
                        break;      

                    default:
                        break;
                }

            }
        }
                
        /* set the operating mode */
        capabilities->operatingModes = XWIFI_OPERATING_MODE_MANAGED; /* For now just support managed. Need to query the driver to find out if it supports managed mode or not */
        
       
        /*Get Encryption standards */

        /*Check if the interface supports WPA/WPA2 */

        capabilities->frequencyBands = 0;
              
        capabilities->encryptionTypes = 0;
        
        wextReq.u.data.pointer = (caddr_t) buffer;
        wextReq.u.data.length = sizeof(buffer);
        wextReq.u.data.flags = 0;

        res = wifi_wext_ioctl(wextData.sockFd,ifName,SIOCGIWRANGE,&wextReq);
        E_CND_BREAK(res);

        range = (struct iw_range *)buffer;

        /* Copying the iwrange information into global buffer, becoz it is required for frequency to channel number conversion */
        memcpy(&iwRangeInfo,range,sizeof(struct iw_range));
        
        if(wextReq.u.data.length >= 300)
        {
            WIFIH_INFO(("%-8.16s  Recommend Wireless Extension v%d or later,\n",
                ifName, range->we_version_source));

            WIFIH_INFO((" Currently compiled with Wireless Extension v%d.\n\n",range->we_version_compiled));
            wextData.wextVersion = range->we_version_compiled;
        }
        else
        {
            WIFIH_INFO(("%-8.16s  Wireless Extension version too old.\n\n",ifName));
        }

        if(range->num_frequency > 0)
        {
            WIFIH_INFO(("No of frequency = [%d]",range->num_frequency));
            int count;
            for(count = 0; count < range->num_frequency; count++)
            {
                WIFIH_INFO(("freq[%d] = [%d]",count,range->freq[count].m));
                /* convert into MHZ and compare */
                if((range->freq[count].m > (2400 * 100000)) && (range->freq[count].m < (5000 * 100000)))
                {   
                    capabilities->frequencyBands |= XWIFI_FREQUENCY_BAND_2_4GHZ;                       
                }
                else if(range->freq[count].m >= (5000 * 100000))
                {
                    capabilities->frequencyBands |= XWIFI_FREQUENCY_BAND_5GHZ;
                }
            }               
        }
		else
		{
			WIFIH_INFO(("No Frequency information found"));
		}
		
		if(!capabilities->frequencyBands)
		{
			WIFIH_INFO(("Hard coding the frequency band to 5GHz, since no frequency information found in SIOCGIWRANGE"));
			capabilities->frequencyBands = XWIFI_FREQUENCY_BAND_5GHZ;
		}
		
        WIFIH_INFO(("Frequency Bands: 0x%x\n", capabilities->frequencyBands));
          
        WIFIH_INFO(("Encryption capabilities : %x\n",range->enc_capa));

        if(range->enc_capa & IW_ENC_CAPA_WPA)
        {
            /*WPA is supported by the interface */
            capabilities->encryptionTypes |= XWIFI_ENCRYPTION_WPA;
            bWPASupported = true;
        }

        if(range->enc_capa & IW_ENC_CAPA_WPA2)
        {
            /*WPA2 is supported by the interface */
            capabilities->encryptionTypes |= XWIFI_ENCRYPTION_WPA2;
            bWPASupported = true;
        }
        
        WIFIH_INFO(("No of encoding sizes : %d\n",range->num_encoding_sizes));

        for(i = 0; i < range->num_encoding_sizes; i++)
        {
            WIFIH_INFO(("encoding_size[%d] = %d\n",i,range->encoding_size[i]));

            if(range->encoding_size[i] == 5)  
            {
                /*WEP64 bit key */
                capabilities->encryptionTypes |= XWIFI_ENCRYPTION_WEP64;
            }
            else if(range->encoding_size[i] == 13)
            {
                /*WEP128 bit key */
                capabilities->encryptionTypes |= XWIFI_ENCRYPTION_WEP128;
            }
        }

        /* set WPS configuration methods for this interface */
        capabilities->wpsConfigMethods = XWIFI_WPS_CONFIG_LABEL | XWIFI_WPS_CONFIG_DISPLAY | XWIFI_WPS_CONFIG_PUSH_BUTTON | XWIFI_WPS_CONFIG_KEYPAD;

        if(bWPASupported)
        {
            /*Get WPS Config */
            /*res = wifi_wext_ioctl(wextData.sockFd,ifName,??????,&wextReq); */
            /*E_CND_BREAK(res);          */
        }


        /* set the features of the wifi interface */
        capabilities->numWEP128KeysSupported = 1; /* for now lets support just 1. Need to query the driver to get the correct information */
        capabilities->numWEP64KeysSupported = 1; /* for now lets support just 1. Need to query the driver to get the correct information */
        
        /* support XWIFI_FEATURE_GET_CONNECTION_INFO */
        capabilities->features = 0;
        capabilities->features |= XWIFI_FEATURE_UUID_AVAILABLE;
        capabilities->features |= XWIFI_FEATURE_SCAN_CONNECTED;
        capabilities->features |= XWIFI_FEATURE_GET_CONNECTION_INFO;
        capabilities->features |= XWIFI_FEATURE_EXTENDED_WPS;
        /* As per WiFiHelper ICD spec v5.0, added functionality to request diagnostic information from the wireless network interface */
        capabilities->features |= XWIFI_FEATURE_DIAGNOSTICS;

        /*
            Initialize the Wifi Config driver connect state machine for wireless extension for this interface 
        */
        wifi_wext_celeno_init_connect_sm(ifName);       
        res = 0;

         /* create the connection check timer */
        memset(&wifiTimer,0,sizeof(wifiTimer));
        wifiTimer.wifi_timer_expired_fn = NULL;

        wifiTimer.timerId = wifi_get_connection_check_timer_id(ifName);  
        wifi_add_timer(ifName,&wifiTimer);
  
    }while(0);

    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function sets the operating mode.
*          This function is not yet implemented
*/
static int32_t wifi_wext_configure_interface(const XWifiIfName ifName,XWifiInterfaceConfig interfaceConfig)
{
    int32_t         res = 0;
    uint32_t        length,
                    enteries,
                    idx;
    char            buffer[64],
                    bMatchFoundFlag = 0;
    XWifiCapabilities  capabilities;
    
    WIFIH_ENTER();

    WIFIH_INFO(("ifName[%s] Mode[%d] RegulatoryDomain[%s]",
                ifName,interfaceConfig.operatingMode,
                interfaceConfig.regulatoryDomain));

    /* Looping map table to fetch given country regulatory domain info */
    if(strlen((char *)interfaceConfig.regulatoryDomain))
    {
        enteries = ((sizeof(CountryRegionMapTable)/sizeof(XWifiWirelessCountryRegion)) - 1/*Excluding last entry*/);
        for(idx = 0; idx < enteries; ++idx)
        {
            WIFIH_INFO_EXTRA(("Index[%03d] countryCode[%s] regionBG_band[%d] regionA_band[%d]",
                            idx,
                            CountryRegionMapTable[idx].countryCode,
                            CountryRegionMapTable[idx].regionBG_band,
                            CountryRegionMapTable[idx].regionA_band));

            /* Check whether the given country found in the map table list */
            if(!strncmp((char *)interfaceConfig.regulatoryDomain, (char *)CountryRegionMapTable[idx].countryCode, 2 /*First 2bytes used for country code*/))
            {
                WIFIH_INFO(("Matched Index[%03d] countryCode[%s] regionBG_band[%d] regionA_band[%d]",
                        idx,
                        CountryRegionMapTable[idx].countryCode,
                        CountryRegionMapTable[idx].regionBG_band,
                        CountryRegionMapTable[idx].regionA_band));
                bMatchFoundFlag = 1;
                break;
            }
        }

        /* Allowing to set country region bands only if the given country code matches found in the list */
        if(bMatchFoundFlag)
        {
            /* Getting wifi regulatory domain from wifi driver */
            memset(buffer,0,sizeof(buffer));
            length = (sprintf(buffer,"CountryCode") + 1);
            res = wifi_wext_iwpriv_get_command(ifName,buffer,length);
            if(strncmp(buffer,(char *)CountryRegionMapTable[idx].countryCode,sizeof(XWifiRegulatoryDomain)))
            {
                /* Setting wifi driver regulatory domain */
                memset(buffer,0,sizeof(buffer));
                length = (sprintf(buffer,"CountryCode=%s", CountryRegionMapTable[idx].countryCode) + 1);
                res = wifi_wext_iwpriv_set_command(ifName,buffer,length);
            }

            /* Getting wifi region_BG(2.4G) band value from wifi driver */
            memset(buffer,0,sizeof(buffer));
            length = (sprintf(buffer,"CountryRegion") + 1);
            res = wifi_wext_iwpriv_get_command(ifName,buffer,length);
            if(CountryRegionMapTable[idx].regionBG_band != atoi(buffer))
            {
                /* Setting wifi wifi region_BG(2.4G) band */
                memset(buffer,0,sizeof(buffer));
                length = (sprintf(buffer,"CountryRegion=%d", CountryRegionMapTable[idx].regionBG_band) + 1);
                if(0 == wifi_wext_iwpriv_set_command(ifName,buffer,length))
                {
                    memset(buffer,0,sizeof(buffer));
                    length = (sprintf(buffer,"CountryRegion") + 1);
                    res = wifi_wext_iwpriv_get_command(ifName,buffer,length);
                }
            }

            /* Getting wifi region_A(5G) band value from wifi driver */
            memset(buffer,0,sizeof(buffer));
            length = (sprintf(buffer,"CountryRegionABand") + 1);
            res = wifi_wext_iwpriv_get_command(ifName,buffer,length);
            if((CountryRegionMapTable[idx].regionA_band != WIFI_REGION_A_BAND_NA) \
                && (CountryRegionMapTable[idx].regionA_band != atoi(buffer)))
            {
                /* Setting wifi wifi region_A(5G) band */
                memset(buffer,0,sizeof(buffer));
                length = (sprintf(buffer,"CountryRegionABand=%d",CountryRegionMapTable[idx].regionA_band) + 1);
                if(0 == wifi_wext_iwpriv_set_command(ifName,buffer,length))
                {
                    memset(buffer,0,sizeof(buffer));
                    length = (sprintf(buffer,"CountryRegionABand") + 1);
                    res = wifi_wext_iwpriv_get_command(ifName,buffer,length);
                }
            }

            /* Updating interface capabilities based on the current setting */
            if(res == 0)
            {
                wifi_wext_get_interface_capabilities(ifName, &capabilities);
            }
        }
        else
        {
            WIFIH_INFO(("Invalid/unsupported country RegulatoryDomain[%s]",
                         interfaceConfig.regulatoryDomain));

            errno = EINVAL;
            res = -1;
        }
    }
    
	WIFIH_EXIT(res);

    return res;
}

/**
*   @brief static function which copies the interface name to iwreq pointer and sends the ioctl 
*   @return returns the return value of ioctl
*/
static int wifi_wext_ioctl(int sockFd,const XWifiIfName ifName, int ioctlId,struct iwreq *iwreq)
{
    int res = 0;

    WIFIH_ENTER_E();
    
    /*copy the interface name to the iwreq  */
    strncpy(iwreq->ifr_name,ifName,strlen(ifName));
    res = ioctl(sockFd,ioctlId,iwreq);

    if(res)
    {
        /* see if the device is plugged out or not */
        if(errno == ENODEV)
        {
            /* device is plugged out. intimate the wifi manager about it */
            wifi_manager_dev_plugged_out((char *)ifName);
        }
    }
    WIFIH_EXIT_E(res);
    
    return res;
}

/**
*   @brief This function is called when the client calls xwifi_request_scan.
*          This function triggers the scanning of A.Ps. 
*          The scanned data is retrieved when the wifi manager thread calls WifiConfigOps->get_scan_results.
*          wifi_wext_get_scan_results function implements the WifiConfigOps->get_scan_results
*
*   @param[in] ifName - name of the wireless interface 
*   @param[in] band - frequency band to be used for scanning. Presently it is not being supported.
*   @return returns 0 on failure, positive value on success                
*/
static int32_t wifi_wext_start_scan(const XWifiIfName ifName, uint8_t  band)
{
    int32_t res = 0;
    struct iwreq wextReq;
    char tmp[50];
    WIFIH_ENTER();

	memset(&wextReq,0,sizeof(struct iwreq));
	wextReq.u.data.length = sprintf(tmp,"SiteSurvey=1") + 1;
	wextReq.u.data.pointer = tmp;
	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_SET_VAR, &wextReq) < 0) 
	{
		WIFIH_INFO(("ioctl SiteSurvey=1 failed"));
		return -1;
	}
    memset(&wextReq,0,sizeof(struct iwreq));
    wextReq.u.data.pointer = NULL;
    wextReq.u.data.length = 0;
    wextReq.u.data.flags = 0;
    
    res = wifi_wext_ioctl(wextData.sockFd,ifName,SIOCSIWSCAN,&wextReq);
    if(res == 0)
    {
        /* 
         * Sleep for while driver do the scan.
         * This is added to overcome 5Ghz band network is not displayed in the network scan 
         * after connection is established to other network 
         */
#ifdef WIFI_HELPER_SCAN_DELAY
        sleep_for(1500);
#endif /* WIFI_HELPER_SCAN_DELAY */

       /* stop the connect state machine timer, so that if the wifi state is CONNECTED_SCANNING,
        it can complete the scan request and then resume the connection checking */
        wifi_set_timer(wifi_get_connection_check_timer_id(ifName),0,wifi_wext_timer_expired);
    }
    WIFIH_EXIT(res);
    return res;
}


/**
*   @brief This function is called when the client calls xwifi_connect.
*          This function does the following
*             - stores the A.P information and encryption to be used for connecting in the connectedAPData 
*               of the wifi interface object by calling the function setWifiConnectedAPInfo. This information is retrieved later 
*               by calling the function getWifiConnectedAPInfo.
*             - sets the Wifi Connect state machine event EVENT_WEXT_ASSOCIATE. 
*               Wifi Manager thread on processing this event, calls the function wifi_wext_associate_with_ap 
*               through the Connect state machine
*
*   @param[in] ifName - name of the wifi interface
*   @param[in] AP - Access point to be connected to
*   @param[in] encyrption - connection keys to be used for connection
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_connect(const XWifiIfName ifName,const XWifiAP * const AP,const XWifiConnect * const encryption)
{
    int32_t res = -1;
    XWifiScanInfo *scanInfoAP = NULL;
    XWifiSSID ssid;
    memset(ssid,0,sizeof(XWifiSSID));
    WifiConnectedAPData connectedAPInfo;
    
    /*first get the XWifiScanInfo object */
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));

    do
    {
        /* clear off all the events in the Event Queue, so that there are no backlogs */
        wifi_connect_clear_events(ifName);
            
        /*first get the XWifiScanInfo object */
        if(!memcmp(AP->BSSID,xwifi_bss_any,sizeof(XWifiMacAddress)))
        {
            /*if BSSID is not specified, search the scan list with the maximum signal level */
            scanInfoAP = getWifiScanInfoWithMaxSignal(ifName,AP->SSID);
        }
        else
        {
            scanInfoAP = getWifiScanInfoFromMAC(ifName, AP->BSSID);
        }

        
        if(!scanInfoAP)
        {
            /* 
                ScanInfoAP is NULL. It means we do not have the A.P information in our scanned list or the A.P SSID
                is hidden. do not break. Let the wext connect state machine figure out on how to connect.
            */
                        
        }
        /*disassociate with any AP, if associated */
        wifi_wext_set_ssid(ifName, NULL, 0);     

        /* store the connectedAPInfo with AP info and encryption data for later use */
        memset(&connectedAPInfo,0,sizeof(WifiConnectedAPData));
       
        connectedAPInfo.connectedAPInfo = scanInfoAP;
        memcpy(&connectedAPInfo.encryptionInfo,encryption,sizeof(XWifiConnect));
        /* Store the connectedAPInfo both SSID & BSSID, it is required for traversing the scanned AP list based on BSSID */
        memcpy(&connectedAPInfo.apInfo,AP,sizeof(XWifiAP));
        
        setWifiConnectedAPInfo(ifName,&connectedAPInfo);

        /* 
            add the event EVENT_WEXT_ASSOCIATE.            
        */        
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
        res = 0;
        
        
    }while(0);


    pthread_mutex_unlock(&wext_celeno_mutex); 
    WIFIH_INFO(("Released wext_celeno mutex"));
    
    WIFIH_EXIT(res);
    return res;
    
}



/**
*   @brief This function will be called when the client calls xwifi_disconnect.
*          This function disconnects with the presently connected A.P
*   @param[in] ifName - name of the interface
*   @return returns 0 on success, -1 on failure
*/  
static int32_t wifi_wext_disconnect(const XWifiIfName ifName)
{
    int32_t res = 0;
    XWifiSSID ssid;
    WifiConnectedAPData *connectedInfo;
    struct iwreq req;
        
    WIFIH_ENTER();

    /*set the state STATE_WEXT_NOT_ASSOCIATED of the connect state machine */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_NOT_ASSOCIATED);

    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));

    /* clear off all the events in the Event Queue, so that there are no backlogs */
    wifi_connect_clear_events(ifName);
     
    /* get the presently connected AP information for this wifi interface */
    connectedInfo = getWifiConnectedAPInfo(ifName);

    if(connectedInfo)
    {
        switch(connectedInfo->encryptionInfo.encryptionType)
        {
            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2: 
            {
                /* send the mlme disasociation request */   
                struct iw_mlme iwmlme;

                memset(&req,0,sizeof(req));
                memset(&iwmlme,0,sizeof(iwmlme));
                iwmlme.cmd = IW_MLME_DISASSOC;
                iwmlme.reason_code = 8;
                iwmlme.addr.sa_family = ARPHRD_ETHER;

                memcpy(iwmlme.addr.sa_data,connectedInfo->apInfo.BSSID,sizeof(XWifiMacAddress));
                req.u.data.pointer = (caddr_t)&iwmlme;
                req.u.data.length = sizeof(iwmlme);
                
                wifi_wext_ioctl(wextData.sockFd,ifName,SIOCSIWMLME,&req);

               /* follow through and delete the installed WPA keys */
            }
            case XWIFI_ENCRYPTION_WEP128:
            case XWIFI_ENCRYPTION_WEP64:
                  /* remove encyrption keys 
                 ioctl - SIOCSIWENCODE
                 flags - IW_ENCODE_DISABLED
                 */
                memset(&req,0,sizeof(req));
                req.u.encoding.flags = IW_ENCODE_DISABLED;
                wifi_wext_ioctl(wextData.sockFd,ifName,SIOCSIWENCODE,&req);                
                break;
        }
    }

    WIFIH_INFO(("Stopping the connection check timer"));
    /* stop the external timer */
    wifi_set_timer(wifi_get_connection_check_timer_id(ifName),0,wifi_wext_timer_expired);
    
    /*add the event EVENT_WEXT_DISASSOCIATE */
     wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATE);

    /*set the state STATE_WEXT_NOT_ASSOCIATED of the connect state machine */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_NOT_ASSOCIATED);

    /* clear off the ssid */
    memset(ssid,0,sizeof(XWifiSSID));
    res = wifi_wext_set_ssid(ifName,ssid ,0);

    pthread_mutex_unlock(&wext_celeno_mutex);   
    WIFIH_INFO(("Released wext_celeno mutex"));
    WIFIH_EXIT(res);
    return res;
}

/**
*   @brief This function retrieves the scanned results from the wifi driver and adds the access points in the 
*           scanned data into the Scan List for the wifi interface 
*   @param[in] ifName - name of the wireless interface
*   @return - This function returns 
*               - WIFI_SCAN_COMPLETED, if successfully retrieved the scan data from the wifi driver
*               - WIFI_SCAN_FAILED_TRY_LATER, if the driver has set errno=EAGAIN. When this is returned, 
*                                             wifi manager thread should call this function again to get the scan results
*               - WIFI_SCAN_FAILED_NO_DEVICE - if the wifi interface was a hotplug device and has been removed from the system
*               - WIFI_SCAN_FAILED - if the scan failed for some other reason. Wifi manager thread cna call this function again 
*/
static int32_t wifi_wext_get_scan_results(const XWifiIfName ifName)
{
    int32_t res = 0;
    int buflength = IW_SCAN_MAX_DATA;
    struct iwreq wextReq;
    unsigned char *buffer = NULL;
    unsigned char *scanResults = NULL;
    bool bScanCompleted = false;    

    WIFIH_ENTER();

    memset(&wextReq,0,sizeof(struct iwreq));
    do
    {
        /*allocate memory to store scan results */
        scanResults = realloc(buffer,buflength);

        if(scanResults == NULL)
        {
            errno = ENOMEM;
            res = -1;
            if(buffer != NULL)
            {
                free(buffer);
            }

            E_CND_BREAK((res));
        }

        buffer = scanResults;
        wextReq.u.data.pointer = buffer;
        wextReq.u.data.length = buflength;
        wextReq.u.data.flags = 0;

        /* retrieve the scan results*/
        res = wifi_wext_ioctl(wextData.sockFd, ifName, SIOCGIWSCAN, &wextReq);
        if(!res)
        {
            errno = 0;
        }
        
        WIFIH_INFO(("SIOCGIWSCAN : retval = %d : length = [%d] : errno = [%d][%s]\n",res,wextReq.u.data.length,errno,strerror(errno)));
        if(!res && wextReq.u.data.length)
        {
            bScanCompleted = true;
            res = WIFI_SCAN_COMPLETED;
            break;
        }

        /*check for errors */
        if(errno == E2BIG)
        {
            if(wextReq.u.data.length > buflength)
            {
                buflength = wextReq.u.data.length;
            }
            else
            {
                buflength *= 2; /*allocate double the memory */
            }

            WIFIH_INFO(("errno == E2BIG Buff Length{%d -> %d}",wextReq.u.data.length,buflength));
            
#ifdef WIFI_HELPER_SCAN_DELAY
            /* Sleep for while */
            sleep_for(500);
#endif /* WIFI_HELPER_SCAN_DELAY */
            continue;               
        }

        if(errno == EAGAIN || !(wextReq.u.data.length))
        {
            WIFIH_INFO(("errno == EAGAIN || wextReq.u.data.length is zero. Need to try again"));
            /* need to try again after some time */
            
            free(buffer);
            buffer = NULL;
            res = WIFI_SCAN_FAILED_TRY_LATER;
            break;
        }

        /*some other error happened */
        WIFIH_INFO(("Scan failed : errno = %d : %s\n",errno,strerror(errno)));
        free(buffer);
        buffer = NULL;

        if(errno == ENODEV)
        {
            res = WIFI_SCAN_FAILED_NO_DEVICE;
        }
        else
        {
            res = WIFI_SCAN_FAILED;
        }
        break;

        
    }while(!bScanCompleted);

    if(scanResults != NULL && bScanCompleted)
    {
        /* scan data retrieved successfully. Now extract the scan results and add the scan data into the Scan List */
        wifi_wext_extract_scan_results(scanResults,wextReq.u.data.length,ifName);
        free(scanResults);
    }


    if(res == WIFI_SCAN_COMPLETED)
    {
        if(wifi_manager_get_iface_state(ifName) == WIFI_STATE_STA_CONNECTED_SCANNING)
        {
            /* 
                If the wifi state is CONNECTED_SCANNING, then we need to restart the connect state machine timer
               to check the status of the connection (since the wifi interface is already connected to an AP) 
            */
            wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
        }
    }
    WIFIH_EXIT(res);
    return res;
}



/**
*   @brief Static function which extracts the Access point information from the scan results
*   @param[in] scanResults - buffer containing the scan results
*   @param[in] length - length of the scanResults buffer
*   @param[in] ifName - name of the wifi interface
*/  
static int32_t wifi_wext_extract_scan_results(unsigned char *scanResults,int length,const XWifiIfName ifName)
{   
    int32_t res = 0;
    XWifiWirelessEvent eventBuf;
    
    unsigned char *bufptr = NULL;
    unsigned char *scanBufPtr;
    unsigned char *scanBufEnd;
    XWifiScanInfo *scanInfoObject = NULL;
    WifiScanInfoList *scanInfoList;
    int freqBand = 0;
    WIFIH_ENTER();
    
    int encryptIndex = 0;
    memset(&eventBuf,0,sizeof(XWifiWirelessEvent));

    /*each message in the scan result  is : len [2 bytes] + cmd [2 bytes] + data */


    bufptr = scanResults;
    scanBufPtr = scanResults;
    scanBufEnd = scanResults + length;

    /** loop through the scan results and extract the scan data */
    do
    {
        memcpy((char *)&eventBuf,scanBufPtr,IW_EV_LCP_LEN);

        if(eventBuf.len <= IW_EV_LCP_LEN)
        {           
            break;
        }

        
        if(wextData.wextVersion > 18 && hasPointData(eventBuf.cmd))
        {
            memcpy(&eventBuf.e.event.length,scanBufPtr + IW_EV_LCP_LEN, sizeof(__u16) * 2);
            eventBuf.e.event.pointer = (unsigned char *)scanBufPtr + IW_EV_POINT_LEN;
        }       
        else
        {
            memcpy(&eventBuf,scanBufPtr,sizeof(struct iw_event));       
        }

        /* switch for the cmd, and extract appropriate data and fill in the scanInfoObject variable */
        switch(eventBuf.cmd)
        {
            case SIOCGIWAP:
                WIFIH_INFO_EXTRA(("SIOCGIWAP"));
                /*Found a new access point, allocate memory for this AP */

                /* 
                    getWifiScanInfoObject will return if ScanInfoObject if the ScanInfoObject with MAC address 
                    is already present in the list. If not present, it will allocate memory and return. 
                    So scanInfoObject will be valid for different cases in the switch 
                */
                scanInfoObject = getWifiScanInfoObject(ifName,(uint8_t *)eventBuf.e.u.ap_addr.sa_data);

                if(scanInfoObject == NULL)
                {
                    errno = ENOMEM;
                    res = -1;
                    return res;
                }

                /*Get the MAC Address */
                memcpy(scanInfoObject->AP.BSSID,eventBuf.e.u.ap_addr.sa_data,sizeof(XWifiMacAddress) / sizeof(int8_t));

                scanInfoList = (WifiScanInfoList *)container_of(scanInfoObject,WifiScanInfoList,scanInfo);  
                wifi_ie_delete_list(scanInfoList->ielist);                
                scanInfoList->ielist = NULL;
                encryptIndex = 0;
                freqBand = 0;
                break;

            case SIOCGIWMODE:
                WIFIH_INFO_EXTRA(("SIOCGIWMODE"));

                
                if(scanInfoObject == NULL)
                {
                    errno = ENODEV;
                    res = -1;
                    return res;
                }

                /*Get the Mode */
                /*
                if(eventBuf.e.u.mode == IW_MODE_ADHOC)
                {
                    scanInfoObject->APInfo.operatingMode = XWIFI_OPERATING_MODE_AD_HOC;
                }
                else */
                if(eventBuf.e.u.mode == IW_MODE_MASTER)
                {
                    scanInfoObject->APInfo.operatingMode = XWIFI_OPERATING_MODE_MASTER;
                }
                else
                {
                    scanInfoObject->APInfo.operatingMode = XWIFI_OPERATING_MODE_MANAGED;
                }
                
                break;

            case SIOCGIWESSID:
                {
                    WIFIH_INFO_EXTRA(("SIOCGIWESSID"));
                    /* unsigned char *data = (unsigned char *)eventBuf.e.event.pointer; */

                    
                    /*Get the ESSID of the AP */
                    if(eventBuf.e.event.length > 0)/*&& eventBuf.e.event.length < IW_ESSID_MAX_SIZE) */
                    {
                        if(eventBuf.e.event.length > IW_ESSID_MAX_SIZE)
                        {
                            eventBuf.e.event.length = IW_ESSID_MAX_SIZE;
                        }

                        memset(scanInfoObject->AP.SSID,0,sizeof(XWifiSSID));

                        WIFIH_INFO_EXTRA(("length = %d : %p",eventBuf.e.event.length,eventBuf.e.event.pointer));
                        memcpy(scanInfoObject->AP.SSID,eventBuf.e.event.pointer,eventBuf.e.event.length);

                        WIFIH_INFO_EXTRA(("SSID = %s\n",(char *)scanInfoObject->AP.SSID));
                    }
                    
                    break;
                }

            case SIOCGIWFREQ:
              {
                WIFIH_INFO_EXTRA(("SIOCGIWFREQ"));

                /* initializing channel as zero */
                scanInfoObject->APInfo.primaryChannel = 0;

                /* Convert frequency to channel number */
                res = wifi_convert_FreqToChannelNumber( \
                                                    &iwRangeInfo,
                                                    &eventBuf.e.u.freq,
                                                    &scanInfoObject->APInfo.primaryChannel);
                if(res < 0)
                {
                    WIFIH_INFO_EXTRA(("Fail to convert Freq to Ch{Buff[%p] Freq[%p, %d]}",
                                        &iwRangeInfo,&eventBuf.e.u.freq,
                                        eventBuf.e.u.freq.m));
                }

                /* Identifying AP band info based on primary channel number
                 * Primary Channel No: 1~14 -> 2.4GHz
                 *                   : > 14 -> 5GHz
                 */
                if(scanInfoObject->APInfo.primaryChannel > 0 && scanInfoObject->APInfo.primaryChannel <= 14)
                {                   
                    freqBand |= XWIFI_FREQUENCY_BAND_2_4GHZ;
                }
                else if(scanInfoObject->APInfo.primaryChannel > 14)
                {                   
                    freqBand |= XWIFI_FREQUENCY_BAND_5GHZ;
                }
                
                WIFIH_INFO(("SSID:%-20s BSSID[%02X:%02X:%02X:%02X:%02X:%02X] Ch:%02d Freq{m:%d e:%d} Band:%s",
                            scanInfoObject->AP.SSID,
                            scanInfoObject->AP.BSSID[0],scanInfoObject->AP.BSSID[1],scanInfoObject->AP.BSSID[2],
                            scanInfoObject->AP.BSSID[3],scanInfoObject->AP.BSSID[4],scanInfoObject->AP.BSSID[5],
                            scanInfoObject->APInfo.primaryChannel,
                            eventBuf.e.u.freq.m,eventBuf.e.u.freq.e,
                            ((freqBand & XWIFI_FREQUENCY_BAND_2_4GHZ)? "2.4":((freqBand & XWIFI_FREQUENCY_BAND_5GHZ)? "5" : "??"))));

                /*store the frequency */
                ((WifiScanInfoList *)(container_of(scanInfoObject,WifiScanInfoList,scanInfo)))->frequency = eventBuf.e.u.freq.m;
            }
                break;

            case IWEVQUAL:                              
                scanInfoObject->APInfo.rxSignalLevel = wifi_get_normalized_signal_strength((int16_t)eventBuf.e.u.qual.level);
                
                WIFIH_INFO_EXTRA(("rxSignalLevel = %d",scanInfoObject->APInfo.rxSignalLevel));
                break;

            case SIOCGIWENCODE:
                WIFIH_INFO_EXTRA(("SIOCGIWENCODE"));

                WIFIH_INFO_EXTRA(("Encode flags = %x : length = %d\n",eventBuf.e.event.flags,eventBuf.e.event.length));

                if(eventBuf.e.event.flags & IW_ENCODE_DISABLED)
                {
                    /* A.P has no encryption enabled */
                    WIFIH_INFO_EXTRA(("Setting XWIFI_ENCRYPTION_NONE for [%s]",scanInfoObject->AP.SSID));
                    scanInfoObject->APInfo.encryptions[encryptIndex].encryptionType = XWIFI_ENCRYPTION_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;
                }
                else
                {
                    /* Encryption is enabled. Set to WEP by default. If IWEVGENIE is present, this would be over written */                   

                    scanInfoObject->APInfo.encryptions[encryptIndex].encryptionType = XWIFI_ENCRYPTION_WEP64;
                    scanInfoObject->APInfo.encryptions[encryptIndex].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;
                    
                    scanInfoObject->APInfo.encryptions[encryptIndex + 1].encryptionType =  XWIFI_ENCRYPTION_WEP128;
                    scanInfoObject->APInfo.encryptions[encryptIndex + 1].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex + 1].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                    scanInfoObject->APInfo.encryptions[encryptIndex + 1].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;
                }
                break;

            case SIOCGIWRATE:
                {
                    WIFIH_INFO_EXTRA(("SIOCGIWRATE"));
                    int32_t maxrate;
                    struct iw_param *p;
                    bool bIEEEb = false;
                    int noOfParams;
                    
                    p = (struct iw_param *)(scanBufPtr + IW_EV_LCP_LEN);

                    /*Get the no of iw_param structs */

                    noOfParams = eventBuf.len / sizeof(struct iw_param);
                                        
                    maxrate = 0;
                    while(noOfParams)
                    {

                        WIFIH_INFO_EXTRA(("p->value  = %d\n",p->value ));

                        if(p->value > maxrate)
                            maxrate = p->value;

                        if(p->value == 11000000)
                        {
                            bIEEEb = true;
                        }
                        noOfParams--;
                        p++;
                    }
                    
                    if(bIEEEb)
                    {
                        /*IEEE 802.11b */
                        WIFIH_INFO_EXTRA(("AP is of XWIFI_STANDARD_802_11_B"));
                        scanInfoObject->APInfo.standards |= XWIFI_STANDARD_802_11_B;
                    }
                    
                    if(maxrate == 54000000)
                    {
                        /*IEEE 802.11a or 802.11g */
                        if(freqBand & XWIFI_FREQUENCY_BAND_5GHZ)
                        {
                            WIFIH_INFO_EXTRA(("AP is of XWIFI_STANDARD_802_11_A"));
                            scanInfoObject->APInfo.standards |= XWIFI_STANDARD_802_11_A;
                        }
                        
                        if(freqBand & XWIFI_FREQUENCY_BAND_2_4GHZ)
                        {
                            WIFIH_INFO_EXTRA(("AP is of XWIFI_STANDARD_802_11_G"));
                            scanInfoObject->APInfo.standards |= XWIFI_STANDARD_802_11_G;
                        }

                        if(!scanInfoObject->APInfo.standards)
                        {   
                            WIFIH_INFO_EXTRA(("AP is of XWIFI_STANDARD_802_11_G"));
                            scanInfoObject->APInfo.standards |= XWIFI_STANDARD_802_11_G;
                        }
                        
                    }
                    else if(maxrate > 54000000)
                    {
                        /*IEEE 802.11n */
                        WIFIH_INFO_EXTRA(("AP is of XWIFI_STANDARD_802_11_N"));
                        scanInfoObject->APInfo.standards |= XWIFI_STANDARD_802_11_N;
                    }

                }
                
                break;

            case IWEVGENIE:
                {
                    WIFIH_INFO_EXTRA(("IWEVGENIE"));
                    int retval;
                    /* this command has information element in it. Extract the IEs and check for WPA/WPA2 information */
                    retval = extract_ies(&eventBuf,&(scanInfoObject->APInfo.encryptions[0]),&encryptIndex);                 

                   if(encryptIndex == 0)
                    {
                        /*No WPA/WPA2 encryption found. If encyrption is enabled and no WPA/WPA2 found, then this AP shoudl be providing WEP security */

                        WIFIH_INFO_EXTRA(("IWEVGENIE : No encryption info found. So defaulting to WEP"));
                        if(scanInfoObject->APInfo.encryptions[encryptIndex].encryptionType != XWIFI_ENCRYPTION_NONE)
                        {
                            WIFIH_INFO_EXTRA(("Setting XWIFI_ENCRYPTION_WEP64/128 for [%s]",scanInfoObject->AP.SSID));
                            scanInfoObject->APInfo.encryptions[0].encryptionType = XWIFI_ENCRYPTION_WEP64;
                            scanInfoObject->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoObject->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoObject->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;

                            scanInfoObject->APInfo.encryptions[1].encryptionType = XWIFI_ENCRYPTION_WEP128;
                            scanInfoObject->APInfo.encryptions[1].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoObject->APInfo.encryptions[1].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoObject->APInfo.encryptions[1].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;
                        }
                    }
                    else
                    {
                        /* 
                            WPA/WPA2 encryption found. So WEP cannot be enabled. Since we assume encruption type 
                            to be WEP by default, we need to erase this information 
                        */
                        int j;

                        WIFIH_INFO_EXTRA(("WPA/WPA2  information found. Erasing WEP from the encryption array"));
                        for(j = 0;j < XWIFI_MAX_NUM_ENCRYPTIONS; j++)
                        {
                            WIFIH_INFO_EXTRA(("encryption[%d].encryptionType = [0x%x]",j,scanInfoObject->APInfo.encryptions[j].encryptionType));
                            if(scanInfoObject->APInfo.encryptions[j].encryptionType == XWIFI_ENCRYPTION_WEP64
                                   || scanInfoObject->APInfo.encryptions[j].encryptionType == XWIFI_ENCRYPTION_WEP128)
                            {
                               WIFIH_INFO_EXTRA(("setting the encryptionType to  XWIFI_ENCRYPTION_UNDEF"));
                                scanInfoObject->APInfo.encryptions[j].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            }
                   
                        }

                        /*If both WPA and WPA2 are enabled, then put the WPA2 information in index 0 and WPA in index 1 */
                        if((scanInfoObject->APInfo.encryptions[0].encryptionType == XWIFI_ENCRYPTION_WPA) && 
                            (scanInfoObject->APInfo.encryptions[1].encryptionType == XWIFI_ENCRYPTION_WPA2))
                        {
                                WIFIH_INFO_EXTRA(("Swapping WPA/WPA2 index"));
                                /* swap the information */
                                memcpy(&scanInfoObject->APInfo.encryptions[2],&scanInfoObject->APInfo.encryptions[0],sizeof(XWifiEncryption));
                                memcpy(&scanInfoObject->APInfo.encryptions[0],&scanInfoObject->APInfo.encryptions[1],sizeof(XWifiEncryption));
                                memcpy(&scanInfoObject->APInfo.encryptions[1],&scanInfoObject->APInfo.encryptions[2],sizeof(XWifiEncryption));
                                scanInfoObject->APInfo.encryptions[2].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                        }

                    }
                    break;
                }

            
            case IWEVCUSTOM:
                WIFIH_INFO_EXTRA(("IWEVCUSTOM"));
                break;
            

            default:
                WIFIH_INFO_EXTRA(("default"));
                break;
        }

        scanBufPtr += eventBuf.len;

        
    }while(scanBufPtr + IW_EV_LCP_LEN <= scanBufEnd);

    WIFIH_EXIT(res);
    return res;
    
}

/**
*   @brief This function returns true if the cmd has point data
*/
static bool hasPointData(unsigned int cmd)
{
    switch(cmd)
    {
        case SIOCGIWESSID:
        case IWEVCUSTOM:
        case SIOCGIWENCODE:
        case IWEVGENIE:
            return true;

        default:
            return false;
    }
}


/**
*   @brief This function is called when the client calls xwifi_abort_scan 
*/
static int32_t wifi_wext_abort_scan(const XWifiIfName ifName)
{
    int32_t res = 0;

    /*res = wifi_wext_ioctl(wextData.sockFd, ifName, SIOCGIWSCAN, &wextReq); */
    return res;
}


/***************************************************************************
                ----------------------------------------    
//IE Format ->| 1 byte IE code | 1 byte IE Length | Data |
                ----------------------------------------

****************************************************************************/
/**
*   @brief this function extracts the data from the information elements, specifically the WPA and WPA2 data.
*          If WPA/WPA2 data is found, encryption parameter is populated accordingly
*
*   @param[in] eventBuf - Wireless event buffer containing the IEs
*   @param[out] encryption - encryption info is filled in this structure
*   @param[in][out] iIndex - index to be used in encryption array. This variable is incremented if valid WPA/WPA2 is found
*                            and filled in the encryption parameter
*/
static int extract_ies(XWifiWirelessEvent *eventBuf,XWifiEncryption *encryption,int *iIndex)
{
    unsigned char *iebuf;
    bool bCompleted = false;
    int ieLength = 0;
    unsigned char ouiWPA[] = {0x00,0x50,0xf2}; /* oui for WPA */
    unsigned char ouiWPA2[] = {0x00,0x0f,0xac}; /* oui for WPA2 */
    int retval = -1;
    XWifiScanInfo *scanInfo;
    WifiScanInfoList *scanInfoList;
    XWifiAPInformation *apInfo;
    uint8_t *ie;
    XWifiEncryption *xwifiEncryp = encryption;

    /* point to the ie buffer */
    iebuf = (unsigned char *)(eventBuf->e.event.pointer);

    /* 
        We need to store the information elements in the ScanInfoList. WifiScanInfoList has ielist variable, we need to retrieve 
        WifiScanInfoList from encryptions input parameter and hence the below code 

        encryption structure is stored inside XWifiAPInformation, and XWifiAPInformation structure is stored inside
        XWifiScanInfo, and XWifiScanInfo is stored inside WifiScanInfoList.

        So use container_of macro to retrieve the WifiScanInfoList pointer
    */

    apInfo = (XWifiAPInformation *)container_of(encryption,XWifiAPInformation,encryptions);
    scanInfo = (XWifiScanInfo *)container_of(apInfo,XWifiScanInfo,APInfo);
    scanInfoList = (WifiScanInfoList *)container_of(scanInfo,WifiScanInfoList,scanInfo);    

    do
    {
        retval = -1;
        ieLength = *(iebuf + 1);
        switch(*iebuf)
        {
            case IE_WPA:
                WIFIH_INFO_EXTRA(("IE_WPA"));
                if(ieLength <  8 || ((memcmp(iebuf + 2,ouiWPA,3) != 0))) /* || (*(iebuf + 5) != 0x01)) */
                {
                    /*Invalid WPA */
                    WIFIH_INFO_EXTRA(("invalid IE_WPA"));
                    break;
                }


                switch(*(iebuf + 5))
                {
                    /* WPA Version 1 */
                    case 0x01:
                        ((XWifiEncryption *)(xwifiEncryp + (*iIndex)))->encryptionType = XWIFI_ENCRYPTION_WPA;
                        retval = extract_wpa_data(iebuf + 6,ieLength,ouiWPA,xwifiEncryp + (*iIndex));

                        /*store the WPA IE */
                        ie = malloc(ieLength + 2);
                        memcpy(ie,iebuf, ieLength + 2);
                        WIFIH_INFO_EXTRA(("IE_WPA : wifi_ie_add_to_list"));

                        /* add the ie to the ielist */
                        scanInfoList->ielist = (struct ielist *)wifi_ie_add_to_list(scanInfoList->ielist,(struct ieattr *)ie);        
                        break;

                    /* WPS */
                    case 0x04:
                        WIFIH_INFO_EXTRA(("WPS IE"));
                        retval = wifi_extract_wps_data((char *)iebuf + 6, ieLength - 6,apInfo);
                        if(!retval)
                        {
                            /*
                                Set the retval to 1, since we increment the iIndex if retval is set to zero.
                                In the case WPS IE, we do not want iIndex to be incremented.
                            */
                            retval = 1;
                        }
                        break;
                }
                
                break;
            case IE_WPA2:
                WIFIH_INFO_EXTRA(("IE_WPA2"));
                if(ieLength >= 4)
                {
                    ((XWifiEncryption *)(xwifiEncryp + (*iIndex)))->encryptionType = XWIFI_ENCRYPTION_WPA2;
                    retval = extract_wpa_data(iebuf + 2,ieLength,ouiWPA2,xwifiEncryp + (*iIndex));

                    /*store the RSN IE               */
                    ie = malloc(ieLength + 2);
                    memcpy(ie,iebuf, ieLength + 2);
                    WIFIH_INFO_EXTRA(("IE_WPA2 : wifi_ie_add_to_list"));

                    /* add the ie to the ielist */
                    scanInfoList->ielist = wifi_ie_add_to_list(scanInfoList->ielist,(struct ieattr *)ie);
                                        
                }
                break;
            default:
                /*unknown ie */
                WIFIH_INFO_EXTRA(("IE UNKNOWN : length = %d\n",*(iebuf + 1)));
                break;
                
        }

        if(retval == 0)
        {
            (*iIndex) = ((*iIndex) + 1 % XWIFI_MAX_NUM_ENCRYPTIONS);
        }
        
        iebuf += (*(iebuf + 1)) + 2;

        /* check if have completed or not */
        if(iebuf >= ((unsigned char *)eventBuf->e.event.pointer + eventBuf->e.event.length))
        {
            /* we have reached the end of the ie buffer. set bCompleted to true */
            bCompleted = true;
        }
    }while(!bCompleted);

    return retval;
}

/**
*   @brief This function sets the SSID to the Wifi interface 
*/
static int wifi_wext_set_ssid(const XWifiIfName ifName, XWifiSSID ssid, int length)
{
    struct iwreq req;

    memset(&req,0,sizeof(struct iwreq));

    req.u.essid.flags = (length  != 0) ? 1: 0;
    req.u.essid.pointer = (caddr_t)ssid;
    
    if(wextData.wextVersion < 21)
    {
        if(length)
            length++;
    }

    req.u.essid.length = length;
    return wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWESSID, &req); 
}

static int32_t wifi_wext_wps_get_cred (const XWifiIfName ifName, XWifiCredentials * const credentials)
{
    struct iwreq req;
	char tmp[100];
    int i;
    int noOfAttempts;
    int retval;
    
	XWifiScanInfo *scanInfoAP = NULL;

    WIFIH_ENTER();
    /* first memset the credentials structure */
    memset(credentials, 0, sizeof(XWifiCredentials));
    
	memset(&req,0,sizeof(struct iwreq));
    memset(tmp, 0, sizeof(tmp));
    
    for(i=0; i < 100; i++)
    {
         if (wifi_wext_ioctl(wextData.sockFd,ifName, SIOCGIWAP, &req) == 0)  
         {
             break;
         }
         sleep_for(200);
    }
    if(i==100)
    {
        WIFIH_INFO(("ioctl SIOCGIWAP failed errno[%s]\n", strerror(errno)));
        retval = -1;
    }
    else
    {
        memcpy(credentials->AP.BSSID,req.u.ap_addr.sa_data,ETH_ALEN);

        noOfAttempts = 0;
        do
        {
            /* Triggering internal scan to get the A.P details */
            retval = wifi_wext_get_scan_results((char *)ifName);
            if(retval == WIFI_SCAN_COMPLETED)
            {
                /* Getting AP scan Info based on MAC */
                scanInfoAP = getWifiScanInfoFromMAC(ifName, credentials->AP.BSSID);
        	    if(scanInfoAP)
        	    {
        	        memset(&req,0,sizeof(struct iwreq));
        	        memset(tmp,0,sizeof(tmp));
                	req.u.essid.pointer = &tmp[0];
                	req.u.essid.length = sizeof(tmp);
                	req.u.essid.flags = 0;
                    
                    /* Getting the currently assoicated AP SSID from driver */
                    if ((wifi_wext_ioctl(wextData.sockFd,ifName, SIOCGIWESSID, &req) ) <0) 
                    {
                       WIFIH_INFO(("ioctl SIOCGIWESSID failed[%s]",strerror(errno)));
                    }
                    else
                    {
                        /* Sometimes IOCTL returns Empty String instead actual ESSID */
                        if(!strncmp((char *)req.u.essid.pointer,"",sizeof("")))
                        {
                            WIFIH_INFO(("AP SSID[%s] Ioctl{SIOCGIWESSID[Empty!!] len[%d]}",scanInfoAP->AP.SSID,req.u.essid.length));
                        }
                        else
                        {
                            /* 
                             * Check if the SSID has been changed or not, if it is changed then 
                             * update the latest SSID in the scan info list
                             */
                            if(strncmp((char *)scanInfoAP->AP.SSID,(char *)req.u.essid.pointer,XWIFI_MAX_SSID_LENGTH))
                            {
                                WIFIH_INFO(("A.P SSID has changed[%s -> %s]",scanInfoAP->AP.SSID,(char *)req.u.essid.pointer));
                                memcpy((char*)scanInfoAP->AP.SSID,(char *)req.u.essid.pointer,XWIFI_MAX_SSID_LENGTH);
                            }
                            else
                            {
                                WIFIH_INFO(("A.P information found SSID[%s] len[%d]",(char *)req.u.essid.pointer,req.u.essid.length));
                            }
                        }
                        break;
                    }
                }
            }

            WIFIH_INFO(("AP not found : triggering internal scan to get the A.P details"));
            noOfAttempts++;
            
        }while(noOfAttempts < 3);

        if(noOfAttempts >= 3)
        {
            WIFIH_INFO(("this cannot happen. If it happens, something wrong is going on....ALERT"));
            retval = -1;
        }
        else
        {   
            retval = 0;
            do 
            {
                strncpy((char*)credentials->AP.SSID,(char *)scanInfoAP->AP.SSID,strlen((char *)scanInfoAP->AP.SSID));

            	WIFIH_INFO(("WPS SSID %s\n",scanInfoAP->AP.SSID));
                
                req.u.data.length = sprintf(tmp,"AuthMode")+1;
                req.u.data.pointer = &tmp[0];
                req.u.data.flags = 0x15;
                if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req) < 0) 
                {
                    WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
                    retval = -1;
                    break;
                }
                WIFIH_INFO(("WPS Auth mode %s\n",tmp));
                credentials->connectionKey.encryptionType = XWIFI_ENCRYPTION_NONE;
                if(!strcmp(tmp,"WPA2PSK"))
                    credentials->connectionKey.encryptionType = XWIFI_ENCRYPTION_WPA2;
                else if(!strcmp(tmp,"WPAPSK"))
                    credentials->connectionKey.encryptionType = XWIFI_ENCRYPTION_WPA;
                else if(!strcmp(tmp,"OPEN"))
                    credentials->connectionKey.u.WEP128.authAlg = XWIFI_WEP_AUTH_ALG_OPEN;
                else if(!strcmp(tmp,"SHARED"))
                    credentials->connectionKey.u.WEP128.authAlg = XWIFI_WEP_AUTH_ALG_SHARED_KEY;

                memset(tmp, 0, sizeof(tmp));
                
                if(  credentials->connectionKey.encryptionType == XWIFI_ENCRYPTION_WPA ||
                     credentials->connectionKey.encryptionType == XWIFI_ENCRYPTION_WPA2)
                {
                    req.u.data.length = sprintf(tmp,"WPAPSK")+1;
                    req.u.data.pointer = &tmp[0];
                    req.u.data.flags = 0x15;
                    retval = wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req);
                    if (retval < 0) 
                    {
                        WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
                        retval = -1;
                        break;
                    }

                    WIFIH_INFO(("WPA PSK[%s] Len[%d] retval[%d]", (char*)tmp, req.u.data.length, retval));

                    memset(&req,0,sizeof(struct iwreq));
                    memset(tmp, 0, sizeof(tmp));
                    req.u.data.length = sprintf(tmp,"WPAPSK")+1;
                    req.u.data.pointer = &tmp[0];
                    req.u.data.flags = 0x15;
                    retval = wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req);
                    if (retval < 0) 
                    {
                        WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
                        retval = -1;
                        break;
                    }

                    WIFIH_INFO(("WPA PSK[%s] Len[%d] retval[%d]", (char*)tmp, req.u.data.length, retval));

#if 1
                    /* Truncating NUL character length here */
                    req.u.data.length -=1;

                    memset((char*)credentials->connectionKey.u.WPA.u.passphrase.key, 0, XWIFI_WPA_ASCII_KEY_LENGTH);
                    credentials->connectionKey.u.WPA.u.passphrase.length = 0;
                    
                    if((req.u.data.length == XWIFI_WPA_ASCII_KEY_LENGTH) && \
                        (Is_hexAsciiBuffer(tmp,req.u.data.length)== 0))
                    {
                        ascii_to_hex((char*)tmp, (char*)credentials->connectionKey.u.WPA.u.PSK);
                        credentials->connectionKey.u.WPA.isAscii = 0;
                        WIFIH_INFO(("WPA PSK[%s] Ascii[%d]", 
                                (char*)credentials->connectionKey.u.WPA.u.PSK, 
                                credentials->connectionKey.u.WPA.isAscii));
                    }
                    /* Min length will be 8 bytes & Max. length will be 63 bytes excluding NUL character */
                    else if(req.u.data.length >= 8 && req.u.data.length < XWIFI_WPA_ASCII_KEY_LENGTH)
                    {
                        strncpy((char*)credentials->connectionKey.u.WPA.u.passphrase.key,tmp, XWIFI_WPA_ASCII_KEY_LENGTH);
                        credentials->connectionKey.u.WPA.u.passphrase.length = req.u.data.length;
                        credentials->connectionKey.u.WPA.isAscii = 1;

                        WIFIH_INFO(("WPA passphrase[%s] Len[%d] Ascii[%d]", 
                                (char*)credentials->connectionKey.u.WPA.u.passphrase.key, 
                                credentials->connectionKey.u.WPA.u.passphrase.length,
                                credentials->connectionKey.u.WPA.isAscii));
                    }
                    else
                    {
                        WIFIH_INFO(("Invalid WPA/WPA2 credentials!!"));
                        retval = -1;
                    }
#else
                    memset((char*)credentials->connectionKey.u.WPA.u.passphrase.key, 0, XWIFI_WPA_ASCII_KEY_LENGTH);
                    strncpy((char*)credentials->connectionKey.u.WPA.u.passphrase.key,tmp, XWIFI_WPA_ASCII_KEY_LENGTH);

                    credentials->connectionKey.u.WPA.u.passphrase.length = \
                         ((req.u.data.length < XWIFI_WPA_ASCII_KEY_LENGTH)? req.u.data.length : XWIFI_WPA_ASCII_KEY_LENGTH);

                    if(credentials->connectionKey.u.WPA.u.passphrase.length <= XWIFI_WPA_ASCII_KEY_LENGTH)
                    {
                        credentials->connectionKey.u.WPA.isAscii = 1;
                    }
                    else
                    {
                        credentials->connectionKey.u.WPA.isAscii = 0;
                    }
#endif /* #if 0 */

                    WIFIH_INFO(("WPA passphrase[%s] Len[%d] Ascii[%d]", 
                                (char*)credentials->connectionKey.u.WPA.u.passphrase.key, 
                                credentials->connectionKey.u.WPA.u.passphrase.length,
                                credentials->connectionKey.u.WPA.isAscii));
                }
                else //WEP ????
                {
                    req.u.data.length = sprintf(tmp,"EncrypType")+1;
                    req.u.data.pointer = &tmp[0];
                    req.u.data.flags = 0x15;
                    if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req) < 0) 
                    {
                        WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
                        retval = -1;
                        break;
                    }
                    tmp[req.u.data.length] = 0;
                    if(!strcmp(tmp,"WEP"))
                    {
                        req.u.data.length = sprintf(tmp,"Key1")+1;
                        req.u.data.pointer = &tmp[0];
                        req.u.data.flags = 0x15;
                        if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req) < 0) 
                        {
                            WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
                            retval = -1;
                            break;
                        }
                      
                        if(req.u.data.length == 12)
                            credentials->connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP64;
                        else
                            credentials->connectionKey.encryptionType = XWIFI_ENCRYPTION_WEP128;
                        credentials->connectionKey.u.WEP64.defaultKeyIndex = 0;

                        ascii_to_hex(tmp,(char*)&credentials->connectionKey.u.WEP64.key);
                        WIFIH_INFO(("WEP key is %d %s \n",req.u.data.length, tmp));
                    }
                }
                /* check if the A.P's credentials have changed. If it is changed then update it in the 
                    XWifiScanInfo object of the A.P */

                if(credentials->connectionKey.encryptionType != scanInfoAP->APInfo.encryptions[0].encryptionType)
                {
                    WIFIH_INFO(("Encryption of the A.P has changed.. updating the new values"));
                    switch(credentials->connectionKey.encryptionType)
                    {
                        case XWIFI_ENCRYPTION_NONE:
                            WIFIH_INFO(("NONE"));
                            scanInfoAP->APInfo.encryptions[0].encryptionType = XWIFI_ENCRYPTION_NONE;
                            scanInfoAP->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;

                            scanInfoAP->APInfo.encryptions[1].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            scanInfoAP->APInfo.encryptions[2].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            break;

                        case XWIFI_ENCRYPTION_WEP64:
                        case XWIFI_ENCRYPTION_WEP128:
                             WIFIH_INFO(("WEP"));
                            scanInfoAP->APInfo.encryptions[0].encryptionType = XWIFI_ENCRYPTION_WEP64;
                            scanInfoAP->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;

                            scanInfoAP->APInfo.encryptions[1].encryptionType = XWIFI_ENCRYPTION_WEP128;
                            scanInfoAP->APInfo.encryptions[1].pairwiseCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[1].groupCiphers = XWIFI_CIPHER_SUITE_NONE;
                            scanInfoAP->APInfo.encryptions[1].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_NONE;

                            scanInfoAP->APInfo.encryptions[2].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            break;

                        case XWIFI_ENCRYPTION_WPA:
                        case XWIFI_ENCRYPTION_WPA2:
                             WIFIH_INFO(("WPA/WP2"));
                            if((scanInfoAP->APInfo.encryptions[0].encryptionType == credentials->connectionKey.encryptionType) ||  
                                (scanInfoAP->APInfo.encryptions[0].encryptionType == credentials->connectionKey.encryptionType))
                            {
                                break;
                            }

                             WIFIH_INFO(("changed from WPA/WPA2 to WPA2/WPA"));
                            scanInfoAP->APInfo.encryptions[0].encryptionType = credentials->connectionKey.encryptionType;

                            if(credentials->connectionKey.encryptionType == XWIFI_ENCRYPTION_WPA)
                            {
                                scanInfoAP->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_TKIP;
                                scanInfoAP->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_TKIP;
                                scanInfoAP->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_PSK;
                            }
                            else
                            {
                                scanInfoAP->APInfo.encryptions[0].pairwiseCiphers = XWIFI_CIPHER_SUITE_CCMP;
                                scanInfoAP->APInfo.encryptions[0].groupCiphers = XWIFI_CIPHER_SUITE_CCMP;
                                scanInfoAP->APInfo.encryptions[0].authenticationSuite = XWIFI_AUTHENTICATION_SUITE_PSK;
                            }
                            
                            scanInfoAP->APInfo.encryptions[1].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            scanInfoAP->APInfo.encryptions[2].encryptionType = XWIFI_ENCRYPTION_UNDEF;
                            break;
                                
                    }
                }
            } while(0);
        }
    }
	WIFIH_EXIT(retval);
    return retval;
}

static int32_t wifi_wext_wps_gen_pin_code(const XWifiIfName ifName, XWifiDevicePwd * const devicePwd)
{
	struct iwreq req;
	char tmp[20];
    int noOfAttempts = 0;

    
    do
    {
    	memset(&req,0,sizeof(struct iwreq));
        memset(tmp,0,sizeof(tmp));

        WIFIH_INFO(("Generating dev pin : no of attempts = [%d]",noOfAttempts));
    	req.u.data.flags = 0;
    	req.u.data.length = 0;
    	req.u.data.pointer = (void*)0x10;
    	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req) < 0) 
    	{
    		WIFIH_INFO(("ioctl wsc_gen_pin_code failed"));
    		return -1;
    	}
    	memset(&req,0,sizeof(struct iwreq));
    	req.u.data.length = sprintf((char*)tmp,"%s", "get_wps_pincode") + 1;
    	req.u.data.pointer = tmp;  
    	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_PIN_CODE, &req) < 0) 
    	{
    		WIFIH_INFO(("ioctl get_wps_pincode failed"));
    		return -1;
    	}
        

        WIFIH_INFO(("Pin length = [%d]",req.u.data.length));
        if(req.u.data.length == XWIFI_WPS_MAX_DEVICE_PWD_LENGTH)
        {
            tmp[req.u.data.length] = 0;
	        memcpy((char*)*devicePwd,tmp,XWIFI_WPS_MAX_DEVICE_PWD_LENGTH);
            break;
        }
        noOfAttempts++;
    }while(noOfAttempts < 5);

    
	if(noOfAttempts >= 5)
        return -1;

    return 0;
}



static int wifi_wext_wps_completed (const XWifiIfName ifName)
{
    int res,ioctlReturn = 0;
    WifiWPSSMInfo *wpsSMInfo;
    struct iwreq req;
	char tmp[50]="";
    
    
    WIFIH_ENTER();

    res = WIFI_WPS_STATUS_SCANNING;

    wpsSMInfo = getWifiWPSSMInfo((char *)ifName);
    if(!wpsSMInfo)
    {
        WIFIH_EXIT((res));
        return res;
    }

    WIFIH_INFO(("Celeno WPS state is [%d]",wifiCelenoWPSState));
    switch(wifiCelenoWPSState)
    {
        case WIFI_CELENO_WPS_FIND_AP:
        {
            WIFIH_INFO(("WIFI_CELENO_WPS_FIND_AP"));
            memset(&req,0,sizeof(struct iwreq));
            req.u.data.length = sprintf(tmp,"SiteSurvey=1") + 1;
            req.u.data.pointer = tmp;
            if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_SET_VAR, &req) < 0) 
            {
                ioctlReturn = -1;
                WIFIH_INFO(("ioctl SiteSurvey=1 failed"));
                break;
            }
            sleep_for(950);
            
            req.u.data.length = sprintf((char*)tmp,"%s", "get_wps_pin_ap") + 1;
            req.u.data.pointer = tmp;
            if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_GET_WPS_PIN_AP, &req) < 0) 
            {
                ioctlReturn = -1;
                WIFIH_INFO(("ioctl get_wps_pin_ap failed \n"));
                break;
            }
            tmp[req.u.data.length] = 0;
            
            if (req.u.data.length == 0) 
            {
                WIFIH_INFO(("NO A.P in WPS PIN mode found"));
                break;
            }
            WIFIH_INFO(("Found WPS PIN APP is [%s]", tmp));

            memset(wpsPINAP, 0, sizeof(XWifiSSID));
            
            /* copy the A.P SSID */
            strncpy((char *)wpsPINAP,tmp,strlen(tmp));

            /* goto the next state .. */
            wifiCelenoWPSState = WIFI_CELENO_WPS_SEND_CMDS;
            break;
        }

        case WIFI_CELENO_WPS_SEND_CMDS:
        {
            WIFIH_INFO(("WIFI_CELENO_WPS_SEND_CMDS"));
            memset(&req,0,sizeof(struct iwreq));
        	req.u.data.flags = 0;
        	req.u.data.length = 1;
        	req.u.data.pointer = (void*)0xa;
        	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req) < 0) 
        	{
        		ioctlReturn = -1;
        		WIFIH_INFO(("ioctl wsc_conf_mode failed \n"));
        		break;
        	}

            memset(&req,0,sizeof(struct iwreq));
        	req.u.data.flags = 0;
        	req.u.data.length = (wpsSMInfo->u.registerInfo.deviceConfigMethod == XWIFI_WPS_CONFIG_PUSH_BUTTON) ? 2 : 1;
        	req.u.data.pointer = (void*)0xb;
        	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req) < 0) 
        	{
        		ioctlReturn = -1;
        		WIFIH_INFO(("ioctl wsc_mode failed"));
        		break;
        	}

            if(wpsSMInfo->u.registerInfo.deviceConfigMethod != XWIFI_WPS_CONFIG_PUSH_BUTTON)
            {
                wifiCelenoWPSState = WIFI_CELENO_WPS_SET_AP;
            }
            else
            {
                wifiCelenoWPSState = WIFI_CELENO_WPS_START_WPS;
            }
            break;
        }

        case WIFI_CELENO_WPS_SET_AP:
        {
            WIFIH_INFO(("WIFI_CELENO_WPS_SET_AP"));
            memset(&req,0,sizeof(struct iwreq));
    		req.u.data.flags = 0;
    		req.u.data.length = 1;
    		req.u.data.pointer = 0;
    		if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req) < 0) 
    		{
    			ioctlReturn = -1;
    			WIFIH_INFO(("ioctl wsc_cred_count failed "));
    			break;
    		}
            
    		memset(&req,0,sizeof(struct iwreq));
    		req.u.data.length = sprintf(tmp,"%s",wpsPINAP) + 1;
    		req.u.data.pointer = tmp;
    		req.u.mode = (int)&tmp[0];
    		req.u.data.flags = 0xd;
    		if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_SET_WPS_PIN_AP, &req) < 0) 
    		{
    			ioctlReturn = -1;
    			WIFIH_INFO(("ioctl wsc_ssid failed "));
    			break;
    		}

            /* Goto the next state */
            wifiCelenoWPSState = WIFI_CELENO_WPS_START_WPS;
            break;
        }

        case WIFI_CELENO_WPS_START_WPS:
        {
            WIFIH_INFO(("WIFI_CELENO_WPS_START_WPS"));
            memset(&req,0,sizeof(struct iwreq));
        	req.u.data.flags = 0;
        	req.u.data.length = 0;
        	req.u.data.pointer = (void*)0xe;
        	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req) < 0) 
        	{
        		ioctlReturn = -1;
        		WIFIH_INFO(("ioctl wsc_start failed"));
        		break;
        	}

            WIFIH_INFO(("WPS Started"));
            
            /* Goto the next state */
            wifiCelenoWPSState = WIFI_CELENO_WPS_STARTED;
            break;
        }

        case WIFI_CELENO_WPS_STARTED:
        {
            WIFIH_INFO(("WIFI_CELENO_WPS_STARTED"));
            memset(&req,0,sizeof(struct iwreq));
        	req.u.data.length = sprintf(tmp,"WPSStatus")+1;
        	req.u.data.pointer = &tmp[0];
            req.u.data.flags = 0x15;
        	if (wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &req) < 0) 
        	{
        		ioctlReturn = -1;
        		WIFIH_INFO(("ioctl WPSStatus failed"));
                res = WIFI_WPS_STATUS_FAILED;
        		break;
        	}
            
            tmp[req.u.data.length] = 0;
            WIFIH_INFO(("WPSStatus = [%s]",tmp));
            
        	if (!strcmp(tmp,"Success")) 
            {
                WIFIH_INFO(("WPS completed\n"));
        		res = WIFI_WPS_STATUS_COMPLETED;
                break;
            }
            else if (!strcmp(tmp,"Failed")) 
            {
                WIFIH_INFO(("WPS failed\n"));
                res = WIFI_WPS_STATUS_FAILED;
                break;
            }
            else if (!strncmp(tmp,"In Process", strlen("In Process"))) 
            {
                WIFIH_INFO(("WPS In Process\n"));
                res = WIFI_WPS_STATUS_IN_PROGRESS;
                break;
            }
            else
            {
                res = WIFI_WPS_STATUS_SCANNING;
            }         
            
            break;
        }

        default:  
            res = WIFI_WPS_STATUS_SCANNING;
            break;
    }
   

    if((ioctlReturn != 0) && (errno == ENODEV))
    {
        res = WIFI_WPS_STATUS_FAILED_NO_DEV;
    }

    if((res != WIFI_WPS_STATUS_IN_PROGRESS) && (res != WIFI_WPS_STATUS_SCANNING))
    {
        WIFIH_INFO(("Reset WPS state!"));
        /* Clearing the previous WPS State here */
        wifiCelenoWPSState = 0;
    }
    WIFIH_EXIT((res));

    return res;
}


static int32_t wifi_wext_start_wps(const XWifiIfName ifName,const XWifiRegisterEx *registerInfo)
{
    int32_t res;
    WifiWPSSMInfo *wpsSMInfo;
    struct iwreq req;
	char tmp[50]="";
    WifiIfaceObject *ifaceObject;

    WIFIH_ENTER();

    res = 0;

    /* copy the Register info */

    do
    {
        wpsSMInfo = getWifiWPSSMInfo((char *)ifName);
        E_CND_BREAK((!wpsSMInfo));
        
        memset(&req,0,sizeof(struct iwreq));
    	req.u.essid.pointer = &tmp[0];
    	req.u.essid.length = 0;
    	req.u.essid.flags = 0;
        
        if ((res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWESSID, &req) ) <0) 
        {
           WIFIH_INFO(("ioctl SIOCSIWESSID failed "));
           break;
        }

        memcpy(&wpsSMInfo->u.registerInfo,registerInfo,sizeof(XWifiRegister));
       
        /* retreive the WifiIfaceObject for the ifName. If not present, then return failure */
        ifaceObject = getWifiInterfaceObject(ifName);
        
        if(registerInfo->deviceConfigMethod != XWIFI_WPS_CONFIG_PUSH_BUTTON)
        {
            memset(wpsPINAP, 0, sizeof(XWifiSSID));

            /* Check whether the SSID is given by the user */
            if (!strcmp((const char *)wpsSMInfo->u.registerInfo.SSID, ""))
            {
            	/* SSID is not given: Trigger to find out AP by scanning */
            	wifiCelenoWPSState = WIFI_CELENO_WPS_FIND_AP;
            }
            else /* SSID is given: Trigger to send WPS command */
            {
               /* copy the A.P SSID */
	           strncpy((char *)wpsPINAP,(const char *)wpsSMInfo->u.registerInfo.SSID,strlen((const char *)wpsSMInfo->u.registerInfo.SSID));
	           wifiCelenoWPSState = WIFI_CELENO_WPS_SEND_CMDS;
            }

#ifdef WIFI_HELPER_DEBUG
            memset((char *)tmp, 0, sizeof(tmp));
            strncpy((char *)tmp,(char *)wpsSMInfo->u.registerInfo.devicePwd,XWIFI_WPS_MAX_DEVICE_PWD_LENGTH);
            
            WIFIH_INFO(("Start WPS PIN : registerInfo : SSID[%s] PIN[%s] state[%d]",
                            wpsPINAP,tmp, wifiCelenoWPSState));
#endif /* WIFI_HELPER_DEBUG */
        }
        else
        {
            wifiCelenoWPSState = WIFI_CELENO_WPS_SEND_CMDS;
            WIFIH_INFO(("Start WPS PBC : registerInfoEx : state[%d]",wifiCelenoWPSState));
        }

        res = 0;
    }while(0);

    WIFIH_EXIT((res));
    return res;    
}


static int32_t wifi_wext_stop_wps(const XWifiIfName ifName)
{
	struct iwreq req;
    int32_t res;


    WIFIH_ENTER();
    
	memset(&req,0,sizeof(struct iwreq));
	req.u.data.flags = 0;
	req.u.data.length = 0;
	req.u.data.pointer = (void*)0xf;

    res = wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_WPS_CMD, &req);
	if (res < 0) 
	{
		WIFIH_INFO(("ioctl wsc_stop failed \n"));
	}

    WIFIH_EXIT((res));
    return res;    
}


/**
*   @brief This function will be called when the client calls xwifi_power_control.
*   @param[in] ifName - name of the wireless interface
*   @param[in] powerState - power state to be set. Should be one of XWIFI_POWER_* constants 
*   @return returns 0 on success, -1 on failure
*/
static int32_t wifi_wext_power_control(const XWifiIfName ifName,const uint32_t powerState)
{
    struct iwreq req;
    
    memset(&req,0,sizeof(struct iwreq));

    WIFIH_INFO(("ifName[%s] PowerControl State[%d]", ifName, powerState));

    switch(powerState)
    {
        case XWIFI_POWER_OFF:
        {
/*
 * Commented, because the code is not required any more, since this was already taken care 
 * in xwifi_power_control() API based on wifi helper connected/connecting state machine
 */
#if 0
            WifiConnectedAPData *connectedAPInfo;

            /*check if scan is in progress or client is connected to access point */
            connectedAPInfo = getWifiConnectedAPInfo(ifName);

            if(connectedAPInfo)
            {
                /*connected to an access point, so cannot power off the wifi interface */
                if(connectedAPInfo->connectedAPInfo != NULL)
                {
                    errno = EAGAIN;
                    return -1;
                }
            }
#endif /* #if 0 */
            req.u.power.disabled = 1;
         }
            break;

        case XWIFI_POWER_ON:
            req.u.power.disabled = 0;
            break;

        default:
            return -1;
    }

    return wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWPOWER, &req);
}
    

/**
* TODO : Take the MAC of the associated AP from getConnectedAPInfo function, instead of comparing with zero address
*/

/**
*   @brief This function is called by the wifi_wext_check_if_associated function to check if the wifi interface
*          is associated with the A.P or not.
*          This function does the SIOCGIWAP ioctl to get the present associated A.P. If this ioctl returns 
*          NULL MAC address, it means that the wifi interface is not associated with any A.P
*   @param[in] ifName - name of the wireless interface
*   @return returns 1 if associated with any A.P, else returns 0
*/
static uint8_t wifi_wext_is_associated_with_ap(char *ifName)
{
 /* Increased buffer size to 200bytes in order to overcome stack memory corruption when AP configured with 32bytes SSID */
 #define MAX_ASSOCIATED_BUFFER_SIZE     200 /* 100 */
    int res;
    struct iwreq wextReq;
    unsigned char buffer[MAX_ASSOCIATED_BUFFER_SIZE];
    XWifiMacAddress zeroAddr;
    
    WIFIH_ENTER();

    memset(&wextReq,0,sizeof(struct iwreq));
    memset(buffer,0,sizeof(buffer));
    memset(zeroAddr,0,sizeof(zeroAddr));
    
	//wextReq.u.data.length = MAX_ASSOCIATED_BUFFER_SIZE;
	wextReq.u.data.length = sprintf((char*)buffer,"%s", "connStatus") + 1;
	wextReq.u.data.pointer = buffer;
	wextReq.u.data.flags = 4;
	strcpy(wextReq.ifr_name,ifName);

    do
    {
        /* get the associated A.P */
		res = ioctl(wextData.sockFd,CELENO_PRIV_CONN,&wextReq);

        E_CND_BREAK((res == -1));
        WIFIH_INFO_EXTRA(("Buffer[%p] Size{Given[%d],Used[%d]}",buffer,sizeof(buffer),strlen((char *)buffer)+ 1 ));
        WIFIH_INFO(("connStatus = [%s]",buffer));
        res = 1;
        /* if the returned mac address is NULL, then it means the wifi interface is not associated with A.P */
		if(!strstr((char*)buffer,"Connected"))
        {
            /*the access point is still not associated */
            res = 0;
        }
    }while(0);
    
    if(res == -1)
        res = 0;            
    

    WIFIH_EXIT(res);
    return res;
}

/**
*   @brief Dummy function 
*/
void wifi_wext_celeno_donothing(char *ifName)
{
    
}


/**
*   @brief This function is called by the wext Connect state machine when the wext connect 
*          event EVENT_WEXT_ASSOCIATE is generated. This function can be called for other events as well
*          depending on the state of the wext connect state machine. 
*          Please see 'wifi_wext_conn_state_table' function table in wifi_wext_sm.c for all the possibilities.
*
*          This function associates with the A.P. Access Point and encryption information for the association is retrieved
*          by calling the getWifiConnectedAPInfo for the ifName. This function then sends series of ioctls depending on the 
*          encryption type set in the XWifiConnect structure by the client when it called xwifi_connect
*
*          This function first sets the wext connect state machine state to STATE_WEXT_ASSOCIATING. 
*          After sending the appropriate ioctls, it generates wext connct state machine event EVENT_WEXT_CHECK_FOR_AP
*          by calling wifi_supp_pae_set_event(ifName,SUPP_PAE_EVENT_EXTERNAL,EVENT_WEXT_CHECK_FOR_AP) if everything was successful
*          If any ioctl fails, it set the wext connect state machine event EVENT_WEXT_DISASSOCIATED.
*
*   @param[in] ifName - name of the wireless interface 
*   @return returns none
*/
void wifi_wext_celeno_associate_with_ap(char *ifName)
{
    int32_t res = -1;
    XWifiSSID ssid;
    memset(ssid,0,sizeof(XWifiSSID));
    struct iwreq req;
    
    WifiConnectedAPData *connectedAPInfo;
    XWifiScanInfo *scanInfoAP = NULL;
    
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));
    do
    {
        
        /*set the state to STATE_WEXT_ASSOCIATING */
        wifi_conn_sm_set_state(ifName, STATE_WEXT_ASSOCIATING);

        scanInfoAP = scanForWifiScanInfoObject(ifName,NULL);
        if(!scanInfoAP)
        {
            /*  No ScanInfo Object is found.
                We might need to scan again 
            */
            WIFIH_INFO(("No ScanInfoObject found. We need to trigger internal scan : setting event EVENT_WEXT_INTERNAL_SCAN"));
            wifi_connect_add_event(ifName,EVENT_WEXT_INTERNAL_SCAN);
            break;
                
        }
        
               
         /* get the connectedAPInfo for this wifi interface */
        connectedAPInfo = getWifiConnectedAPInfo(ifName);
        
        switch(connectedAPInfo->encryptionInfo.encryptionType)
        {
            case XWIFI_ENCRYPTION_NONE:

                /*Set Encode */
                memset(&req,0,sizeof(struct iwreq));
                req.u.data.pointer = (caddr_t) NULL;
                req.u.data.flags = IW_ENCODE_DISABLED;              
                req.u.data.length = 0;
                
                WIFIH_INFO(("SIOCSIWENCODE"));
                res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWENCODE, &req);
                E_CND_BREAK((res));

              
                break;

            case XWIFI_ENCRYPTION_WEP64:
            case XWIFI_ENCRYPTION_WEP128:
            {
                int defKeyIndex;
                /*Set Encode */
                memset(&req,0,sizeof(struct iwreq));

              
                if(connectedAPInfo->encryptionInfo.u.WEP64.authAlg == XWIFI_WEP_AUTH_ALG_OPEN)
                {
                    req.u.encoding.flags |= IW_ENCODE_OPEN;
                }
                else
                {
                    req.u.encoding.flags |= IW_ENCODE_RESTRICTED;
                }
                
                /*store the index */
                if(connectedAPInfo->encryptionInfo.u.WEP64.defaultKeyIndex >= XWIFI_MAX_NUM_WEP_KEYS)
                {
                    WIFIH_INFO(("Invalid key index [%d] : should be between 0 and [%d]",connectedAPInfo->encryptionInfo.u.WEP64.defaultKeyIndex,XWIFI_MAX_NUM_WEP_KEYS - 1));
                    res = -1;
                    break;
                }
                defKeyIndex = connectedAPInfo->encryptionInfo.u.WEP64.defaultKeyIndex + 1;

                WIFIH_INFO(("defaultlKeyIndex = [%d] : defKeyIndex = [%d]",connectedAPInfo->encryptionInfo.u.WEP64.defaultKeyIndex,defKeyIndex));
                if((defKeyIndex > 0) && (defKeyIndex <  IW_ENCODE_INDEX))
                {
                    req.u.encoding.flags |= defKeyIndex;
                }


                /*store the key */
                req.u.encoding.pointer = (caddr_t) connectedAPInfo->encryptionInfo.u.WEP64.key;

                /*store key length (in bytes) */
                if(connectedAPInfo->encryptionInfo.encryptionType == XWIFI_ENCRYPTION_WEP64)
                {
                    req.u.encoding.length = sizeof(XWifiWEP64Key);  
                }
                else
                {
                    req.u.encoding.length = sizeof(XWifiWEP128Key);
                }
                

                WIFIH_INFO(("XWIFI_ENCRYPTION_WEP64 : SIOCSIWENCODE"));
                res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWENCODE, &req);
                E_CND_BREAK(res);

                /*set the authentication algorithm */

                memset(&req,0,sizeof(struct iwreq));
                req.u.param.flags = IW_AUTH_80211_AUTH_ALG & IW_AUTH_INDEX;
                if(connectedAPInfo->encryptionInfo.u.WEP64.authAlg == XWIFI_WEP_AUTH_ALG_OPEN)
                {
                    req.u.param.value = IW_AUTH_ALG_OPEN_SYSTEM;
                }
                else
                {
                    req.u.param.value = IW_AUTH_ALG_SHARED_KEY;
                }
                
                res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                            
                WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_ALG_OPEN_SYSTEM : retval = %d\n",res));

            }     
                break;

                

            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
                {
                    uint8_t ieType;
                    char buf[100];
                    uint8_t         PSK[XWIFI_WPA_KEY_LENGTH + 1];
                    XWifiEncryption *wifiEnc = NULL;
                    XWifiEncryption tmpEnc;
                    int i;

                    if(connectedAPInfo->connectedAPInfo)
                    {
                        for(i = 0; i < XWIFI_MAX_NUM_ENCRYPTIONS;i++)
                        {
                            if(connectedAPInfo->connectedAPInfo->APInfo.encryptions[i].encryptionType == connectedAPInfo->encryptionInfo.encryptionType)
                            {
                                wifiEnc = &connectedAPInfo->connectedAPInfo->APInfo.encryptions[i];
                                break;
                            }

                        }
                    }
                    
                    
                    if(wifiEnc == NULL)
                    {
                        WIFIH_INFO(("Encryption settings provided by the client do not match with that of A.P"));                     

                        /* Even though encryption settings provided by the client do not match, lets still try to connect
                            with the A.P using the settings provided by the client.
                        */
                        
                        memset(&tmpEnc,0,sizeof(tmpEnc));
                        tmpEnc.encryptionType = connectedAPInfo->encryptionInfo.encryptionType;
                        tmpEnc.authenticationSuite = XWIFI_AUTHENTICATION_SUITE_PSK;
                        if(tmpEnc.encryptionType == XWIFI_ENCRYPTION_WPA)
                        {
                            tmpEnc.pairwiseCiphers = XWIFI_CIPHER_SUITE_TKIP;
                            tmpEnc.groupCiphers = XWIFI_CIPHER_SUITE_TKIP;
                        }
                        else
                        {
                            tmpEnc.pairwiseCiphers = XWIFI_CIPHER_SUITE_CCMP;
                            tmpEnc.groupCiphers = XWIFI_CIPHER_SUITE_CCMP;                            
                        }

                        wifiEnc = &tmpEnc;
                    }

/* NAN - Commented for testing purpose */
#if 0
                    if(connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.length == XWIFI_WPA_ASCII_KEY_LENGTH)
                    {
                        char tmp[50]="";

                        memset(&req,0,sizeof(struct iwreq));
                    	req.u.essid.pointer = &tmp[0];
                    	req.u.essid.length = 0;
                    	req.u.essid.flags = 0;
                        
                        if ((res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWESSID, &req) ) <0) 
                        {
                           WIFIH_INFO(("ioctl SIOCSIWESSID failed "));                          
                        }
                        WIFIH_INFO(("SIOCSIWESSID : retval = %d\n",res));
                    }
#endif /* #if 0 */

                    /*Set Auth algorithm */
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_80211_AUTH_ALG & IW_AUTH_INDEX;
                    req.u.param.value = IW_AUTH_ALG_OPEN_SYSTEM;
                   
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                                
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_ALG_OPEN_SYSTEM : retval = %d\n",res));

                    
                    
                    /*set WPA */
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_WPA_VERSION & IW_AUTH_INDEX;

                    if(connectedAPInfo->encryptionInfo.encryptionType == XWIFI_ENCRYPTION_WPA)
                    {
                        req.u.param.value = IW_AUTH_WPA_VERSION_WPA;
                        ieType = IE_WPA;
                    }
                    else
                    {
                        req.u.param.value = IW_AUTH_WPA_VERSION_WPA2;
                        ieType = IE_WPA2;
                    }
                    
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                                
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_WPA_VERSION_WPA : retval = %d\n",res));

                    
                    /*set Pairwise cipher */
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_CIPHER_PAIRWISE & IW_AUTH_INDEX;

                    if( (wifiEnc->pairwiseCiphers & IW_AUTH_CIPHER_CCMP  ))
                    {
                        WIFIH_INFO(("IW_AUTH_CIPHER_CCMP selected"));
                        req.u.param.value = IW_AUTH_CIPHER_CCMP;
                    }
                    else if(wifiEnc->pairwiseCiphers & IW_AUTH_CIPHER_TKIP )
                    {
                        WIFIH_INFO(("IW_AUTH_CIPHER_TKIP selected"));
                        req.u.param.value = IW_AUTH_CIPHER_TKIP;
                    }
                    else
                    {
                        req.u.param.value = IW_AUTH_CIPHER_CCMP; /*make this as default */
                    }
                    
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_CIPHER_PAIRWISE  : retval = %d\n",res));


                    /*set group cipher */
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_CIPHER_GROUP & IW_AUTH_INDEX;
                    
                    if((wifiEnc->groupCiphers & IW_AUTH_CIPHER_CCMP ))
                    {
                        WIFIH_INFO(("IW_AUTH_CIPHER_CCMP selected"));
                        req.u.param.value = IW_AUTH_CIPHER_CCMP;
                    }
                    else if(wifiEnc->groupCiphers & IW_AUTH_CIPHER_TKIP)
                    {
                        WIFIH_INFO(("IW_AUTH_CIPHER_TKIP selected"));
                        req.u.param.value = IW_AUTH_CIPHER_TKIP;
                    }
                    else
                    {
                        req.u.param.value = IW_AUTH_CIPHER_CCMP; /*make this default */
                    }
                    
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_CIPHER_GROUP : retval = %d\n",res));
                    
                    /*set key management */
                    
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_KEY_MGMT & IW_AUTH_INDEX;

                    switch(wifiEnc->authenticationSuite)
                    {                   
                        case XWIFI_AUTHENTICATION_SUITE_PSK:
                            req.u.param.value = IW_AUTH_KEY_MGMT_PSK;
                            break;

                        default:
                            req.u.param.value = IW_AUTH_KEY_MGMT_PSK; /*make this default */
                            break;
                    
                    }
                    
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_KEY_MGMT :  0 : retval = %d\n",res));

                    /*set privacy invoked */
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_PRIVACY_INVOKED & IW_AUTH_INDEX;
                    req.u.param.value = 1;
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                                
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_PRIVACY_INVOKED : retval = %d\n",res));

                    
                    /*set unencrypted eapol */
                    
                    memset(&req,0,sizeof(struct iwreq));
                    req.u.param.flags = IW_AUTH_RX_UNENCRYPTED_EAPOL & IW_AUTH_INDEX;
                    req.u.param.value = 0;
                    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWAUTH,&req);
                                
                    WIFIH_INFO(("SIOCSIWAUTH : IW_AUTH_RX_UNENCRYPTED_EAPOL : retval = %d\n",res));

                
                    /*set the IE SIOCSIWGENIE */
                    
                  //  WifiScanInfoList *scanInfoList = (container_of(connectedAPInfo->connectedAPInfo,WifiScanInfoList,scanInfo));
                    #if 0
                    if(connectedAPInfo->connectedAPInfo)
                    {
                        WifiScanInfoList *scanInfoList = (WifiScanInfoList *)(container_of(scanInfoAP,WifiScanInfoList,scanInfo));
                       
                        struct ieattr *ieattr = wifi_ie_get_ie(scanInfoList->ielist,ieType);

                        if(ieattr)
                        {
                            memset(&req,0,sizeof(struct iwreq));
                            req.u.data.pointer = (caddr_t)ieattr;
                            req.u.data.length = (uint16_t)ieattr->ieLength + sizeof(struct ieattr);
                            
                            res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWGENIE,&req);
                            WIFIH_INFO(("SIOCSIWGENIE : retval = %d\n",res));
                        }
                         

                        /*set the frequency */
                        memset(&req,0,sizeof(struct iwreq));
                        int freq = 0;
                                            
                        freq = ((WifiScanInfoList *)(container_of(connectedAPInfo->connectedAPInfo,WifiScanInfoList,scanInfo)))->frequency;
                        WIFIH_INFO(("SIOCSIWFREQ : freq = %d\n",freq));
                        req.u.freq.m = freq * 100000;
                        req.u.freq.e = 1;
                        res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCSIWFREQ,&req);
                        WIFIH_INFO(("SIOCSIWFREQ : retval = %d\n",res));

                        res = 0;
                    }
                    #endif
                    
					memset(&req,0,sizeof(struct iwreq));
                    memset(buf,0,sizeof(buf));
                   
#if 0
                    /* Added this WPA2PSK for WPS PBC reconnect issue incase of 64 hex digits key */
                    if(connectedAPInfo->encryptionInfo.encryptionType == XWIFI_ENCRYPTION_WPA2)
                    {
                        strncpy(buf,"WPA2PSK=",8);
                    }
                    else
#endif /* #if 0 */
                    {
                        strncpy(buf,"WPAPSK=",7);
                    }
                    WIFIH_INFO(("buf = [%s] Len[%d]",buf,(strlen(buf) + 1)));

                    if(connectedAPInfo->encryptionInfo.u.WPA.isAscii)
                    {
                        strncat(buf,(char *)connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key,connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.length);
                    }
                    else
                    {
                        /* Coping WPA PSK to temp buffer */
                        memset((char *)PSK,0, sizeof(PSK));
                        memcpy((char *)PSK,(char *)connectedAPInfo->encryptionInfo.u.WPA.u.PSK,XWIFI_WPA_KEY_LENGTH);

                        /* Converting WPA-PSK Non-Ascii into WPA-Passphrase in Hex digits */
                        WIFIH_INFO(("Converting WPA-PSK Non-Ascii[%s] => WPA-Passphrase in Hex digits",PSK));
                        memset((char *)connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key,0, XWIFI_WPA_ASCII_KEY_LENGTH);
                        hex_to_ascii((char *)PSK,(char *)connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key, XWIFI_WPA_KEY_LENGTH);

                        strncat(buf,(char *)connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key,XWIFI_WPA_ASCII_KEY_LENGTH);
                    }
                    WIFIH_INFO(("WPA buf = [%s] Len[%d]",buf,(strlen(buf) + 1)));                                        

					/* req.u.data.length = sprintf(buf,"WPAPSK=%s", connectedAPInfo->encryptionInfo.u.WPA.u.passphrase.key) + 1; */
					req.u.data.length = strlen(buf) + 1;
					req.u.data.pointer = buf;
					req.u.mode = (int)&buf[0];

					strcpy(req.ifr_name,ifName);

					res = ioctl(wextData.sockFd,CELENO_PRIV_SET_VAR,&req);
					WIFIH_INFO(("WPAPSK: retval = %d",res));
					if(res < 0)
					{
                        WIFIH_INFO(("Failed IOCTL: WPAPSK: errno[%s]",strerror(errno)));
					}
                    
                }
                
                break;

            case XWIFI_ENCRYPTION_UNSUPPORTED:
                break;
        }

        
        /*Set SSID if everything went through fine */
        if(!res)
        {          
            WIFIH_INFO(("SSID = [%s] BSSID[%02X:%02X:%02X:%02X:%02X:%02X]",connectedAPInfo->apInfo.SSID,
                            connectedAPInfo->apInfo.BSSID[0],connectedAPInfo->apInfo.BSSID[1],connectedAPInfo->apInfo.BSSID[2],
                            connectedAPInfo->apInfo.BSSID[3],connectedAPInfo->apInfo.BSSID[4],connectedAPInfo->apInfo.BSSID[5]));
            res = wifi_wext_set_ssid(ifName,connectedAPInfo->apInfo.SSID,strlen((char *)connectedAPInfo->apInfo.SSID));
            E_CND_BREAK(res);

            /*need to check if associated with the access point */
            /* generate the event EVENT_WEXT_CHECK_FOR_AP */         
            wifi_connect_add_event(ifName,EVENT_WEXT_CHECK_FOR_AP);
        }
        else
        {
            /* check if the device is plugged out or not */
            if(errno == ENODEV)
            {
                /* device plugged out */
                wifi_manager_dev_plugged_out(ifName);
                
            }
            else
            {
                /* generate the event EVENT_WEXT_DISASSOCIATED */                
                wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATED);
            }
        }
        
        
    }while(0);

    pthread_mutex_unlock(&wext_celeno_mutex);   
    WIFIH_INFO(("Released wext_celeno mutex"));
    
    WIFIH_EXIT_VOID();
}


/**
*   @brief This function is called by the wext connect state machine when the event EVENT_WEXT_ASSOCIATED is generated.
*          This function puts the wifi supplicant state machine to appropriate state in the case of WPA/WPA2 encryption
*          to carry out the 4 Way Handshake. In the case of WEP and no encryption, it set the supplicant state machine state
*          to SUPP_PAE_EVENT_FORCE_AUTH, since there is no need to carry out the 4 Way handshake and a timer is started 
*          to check the status of the A.P every 5 seconds. External timer id maintained by the supplicant state machine 
*          is used for this purpose. Please see the enum supp_pae_timers in the wifi_supp_pae_sm.h for more information
*       
*          This function sets the wext connect state machine state to STATE_WEXT_ASSOCIATED. 
*          This function also sets the WifiIfaceObject state to WIFI_STATE_STA_CONNECTED. This state is managed by wifi_manager.h for each
*          wifi interface in the interface list. Please see wifi_manager.c for more information.
*   @param[in] ifName - name of the wifi interface
*/
void wifi_wext_celeno_associated_with_ap(char *ifName)
{
    WifiConnectedAPData *connectedInfo;

    WIFIH_ENTER();
    
    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));
    
    /*set the wifi connect state machine state to STATE_WEXT_ASSOCIATED */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_ASSOCIATED);

    /*
        stop the external timer
    */
    WIFIH_INFO(("Stopping the external timer"));
    wifi_set_timer(wifi_get_connection_check_timer_id(ifName),0,wifi_wext_timer_expired);          

    /* set the WifiIfaceObject state to CONNECTED */
    if(wifi_manager_set_iface_state(ifName,WIFI_STATE_STA_CONNECTED) == -1)
    {
        WIFIH_INFO(("Wifi interface [%s] is in WPS Enrolling state",ifName));

        pthread_mutex_unlock(&wext_celeno_mutex);   
        WIFIH_INFO(("Released wext_celeno mutex"));
        
        WIFIH_EXIT_VOID();
        return;
    }
    

    /*need to fire the event XWIFI_EVENT_CONNECTION_ESTABLISHED */
    connectedInfo = getWifiConnectedAPInfo(ifName);
    
    if(connectedInfo)
    {
        /* get the mac address of the connected A.P and store it */
        wifi_wext_get_connected_ap_bssid(ifName);
        WIFIH_INFO(("encryptionType = %d",connectedInfo->encryptionInfo.encryptionType));
        switch(connectedInfo->encryptionInfo.encryptionType)
        {

            default:
                WIFIH_INFO(("firing XWIFI_EVENT_CONNECTION_ESTABLISHED"));
                wifih_add_event(XWIFI_EVENT_CONNECTION_ESTABLISHED,ifName);

                /*
                    set the supplicant external timer to check the 
                    status of the Access point periodically
                */
                wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
                break;
        }   
    }

    pthread_mutex_unlock(&wext_celeno_mutex);   
    WIFIH_INFO(("Released wext_celeno mutex"));
    
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function will be called by the wifi connect state machine for the event EVENT_WEXT_CHECK_FOR_AP.
*          This function checks if the wifi interface is associate with the A.P or not by calling wifi_wext_is_associated_with_ap.
*          It tries 30 times to check if the wifi interface is associated with the A.P or not.
*          After 30 tries, if the wifi interface is not associated, then the wext connect state machine event EVENT_WEXT_ASSOCIATE
*          is generated to start trying to associate again
*/
void wifi_wext_celeno_check_if_associated(char *ifName)
{
    #define MAX_NO_OF_ATTEMPTS  10

    WIFIH_ENTER();
    uint8_t noOfAttempts = 0;


    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));
    
    /*set the state to STATE_WEXT_CHECKING */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_CHECKING);

    do
    {
        if(wifi_wext_is_associated_with_ap(ifName))
        {
            break;
        }

        if(errno == ENODEV)
        {
            WIFIH_INFO(("Device is plugged out.."));
            /* device is plugged out */
            wifi_manager_dev_plugged_out(ifName);

            pthread_mutex_unlock(&wext_celeno_mutex);   
            WIFIH_INFO(("Released wext_celeno mutex"));
            WIFIH_EXIT_VOID();
            return;
        }
        if(wifi_conn_sm_get_state(ifName) != STATE_WEXT_CHECKING)
        {
            /* If the state is not CHECKING, it means the client has called disconnect.. so break from the loop */
            WIFIH_INFO(("connect state machine for [%s] is not CHECKING. breaking the loop",ifName));
            break;
        }
        sleep_for(1000);
        noOfAttempts++;
    }while(noOfAttempts < MAX_NO_OF_ATTEMPTS);

    if(noOfAttempts < MAX_NO_OF_ATTEMPTS)
    {
        /*associated, add the event EVENT_WEXT_ASSOCIATED */       
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATED);
        
    }   
    else
    {
        /* Not Associated. We need to keep on trying until the client calls disconnect */
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
    }

    pthread_mutex_unlock(&wext_celeno_mutex);   
    WIFIH_INFO(("Released wext_celeno mutex"));
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function sets the wext connect state machine state to STATE_WEXT_NOT_ASSOCIATED
*          for the wifi interface - ifName
*/
void wifi_wext_celeno_disassociate_with_ap(char *ifName)
{
    WIFIH_ENTER();
    /*set the state to STATE_WEXT_CHECKING */
    wifi_conn_sm_set_state(ifName, STATE_WEXT_NOT_ASSOCIATED);  

    WIFIH_EXIT_VOID();
}


/**
*   @brief This function is called to check if the wifi interface is associated
*          with the A.P or not. 
*          This function is called when the external timer expired. External timer is set to 5 seconds.
*          Every 5 seconds this function is called to check the A.P status. If the wifi interface is associated
*          with A.P, the timer is again restarted for 5 seconds.
*          If the wifi interface is not associated and the present state of the wext connect state machine is STATE_WEXT_ASSOCIATED,
*          then it means that the association with the A.P is dropped.
*          So an event XWIFI_EVENT_CONNECTION_DROPPED is fired to the client to notify that the wifi interface is 
*          no longer connected with the A.P, sets the wifi iface object state to WIFI_STATE_STA_CONNECTING and
*          generates the wext connect state machine event to EVENT_WEXT_DISASSOCIATED, so that the re association with the
*          A.P is started. 
*          
*/
void wifi_wext_celeno_check_if_not_associated(char *ifName)
{
    WIFIH_ENTER();

    pthread_mutex_lock(&wext_celeno_mutex);
    WIFIH_INFO(("Acquired wext_celeno mutex"));
    
    /*no need to change the state */
    /*just check if the station is associated with access point. */
    /*If not associated, then need to add event EVENT_WEXT_DISASSOCIATED */

    if(!wifi_wext_is_associated_with_ap(ifName))
    {
        /* check if device is plugged out */
        if(errno == ENODEV)
        {
            WIFIH_INFO(("Device is plugged out.."));
            /* device is plugged out */
            wifi_manager_dev_plugged_out(ifName);

            pthread_mutex_unlock(&wext_celeno_mutex);   
            WIFIH_INFO(("Released wext_celeno mutex"));
            WIFIH_EXIT_VOID();
            return;
        }
          
        /*
            Not associated. Set the event EVENT_WEXT_DISASSOCIATED if the state machine
            is in the state STATE_WEXT_ASSOCIATED, else set the event EVENT_WEXT_DISASSOCIATE
            
        */
        if(wifi_conn_sm_get_state(ifName) == STATE_WEXT_ASSOCIATED)
        {
            /* Notify the client that the connection has dropped. 
                Start tryint to connect to the A.P */
           
            wifih_add_event(XWIFI_EVENT_CONNECTION_DROPPED, ifName);

            /* set the WifiIfaceObject state to CONNECTING */
            wifi_manager_set_iface_state(ifName,WIFI_STATE_STA_CONNECTING);
        }

        /* generate the wext connect state machine event EVENT_WEXT_DISASSOCIATED, so that the reassociation starts again */
        wifi_connect_add_event(ifName,EVENT_WEXT_DISASSOCIATED);
        
    }
    else
    {
        /* restart the timer to recheck the status */
        wifi_set_timer(wifi_get_connection_check_timer_id(ifName),5,wifi_wext_timer_expired);
    }

    pthread_mutex_unlock(&wext_celeno_mutex);   
    WIFIH_INFO(("Released wext_celeno mutex"));
    
    WIFIH_EXIT_VOID();
}



void wifi_wext_celeno_trigger_internal_scan(char *ifName)
{
    WIFIH_ENTER();
    int retval;
    int noOfAttempts;
    uint32_t maxIterations;

    /*set the state to STATE_WEXT_SCANNING_INTERNAL if not called from wifi_wext_wps_get_cred */

    if(wifi_manager_get_iface_state(ifName) != WIFI_STATE_STA_IDLE)
        wifi_conn_sm_set_state(ifName, STATE_WEXT_SCANNING_INTERNAL);
    
    wifi_manager_get_scan_iteration_count(&maxIterations);

    wifi_wext_start_scan(ifName,0);

    /* sleep for 1000 milliseconds */					
    sleep_for(1000);
    
    noOfAttempts = 0;
    do
    {
        retval = wifi_wext_get_scan_results(ifName);
        if(retval == WIFI_SCAN_FAILED_NO_DEVICE)
        {
            WIFIH_INFO(("Device is plugged out.."));
            /* device is plugged out */
            wifi_manager_dev_plugged_out(ifName);
            WIFIH_EXIT_VOID();
            return;        
        }

        if(retval == WIFI_SCAN_COMPLETED)
        {
            if(noOfAttempts >= maxIterations)
            {
                break;
            }
            else
            {
                wifi_wext_start_scan(ifName,0);
            }
        }
        
        sleep_for(1000/*3000*/);
        noOfAttempts++;
    }while(noOfAttempts < (maxIterations+1));


    
    /* set the wext connect sm event EVENT_WEXT_ASSOCIATE if not called from wifi_wext_wps_get_cred */
    if(wifi_manager_get_iface_state(ifName) != WIFI_STATE_STA_IDLE)
        wifi_connect_add_event(ifName,EVENT_WEXT_ASSOCIATE);
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function is called when the external timer is expired.
*          This function calls the function wifi_wext_check_if_not_associated to check the association status with the A.P
*/
static void wifi_wext_timer_expired(const char *ifName,int timerId)
{
    WIFIH_ENTER();
    wifi_wext_celeno_check_if_not_associated((char *)ifName);
    WIFIH_EXIT_VOID();
}



static void wifi_wext_get_connected_ap_bssid(const char *ifName)
{
    struct iwreq req;
    int i;
    WifiConnectedAPData *connectedInfo;
    WIFIH_ENTER();
    
    memset(&req,0,sizeof(struct iwreq));
    for(i=0; i < 100; i++)
    {
        if (wifi_wext_ioctl(wextData.sockFd,ifName, SIOCGIWAP, &req) == 0)  
        {
            break;
        }
        sleep_for(200);
    }
    if(i == 100)
    {
        WIFIH_INFO(("ioctl SIOCGIWAP failed errno[%s]\n", strerror(errno)));
    }
    else
    {
        connectedInfo = getWifiConnectedAPInfo(ifName);
	    memcpy(connectedInfo->apInfo.BSSID,req.u.ap_addr.sa_data,ETH_ALEN);

        #ifdef WIFI_HELPER_DEBUG
        WIFIH_INFO(("Connected to the A.P with BSSID = "));
        for(i = 0; i < sizeof(XWifiMacAddress); i++)
            printf("%x :",connectedInfo->apInfo.BSSID[i]);
        printf("\n");
        #endif
    }
    WIFIH_EXIT_VOID();
}

/**
*   @brief This function returns the set of diagnostic information supported by the wireless network interface
*   @prerequisite - the wifi interface is not powered off
*   @param[in] ifName - name of the wifi interface
*   @param[out] diagnosticTypes - Pointer to a bitfield where one or more XWIFI_DIAGNOSTIC_TYPE_* named
*                                 bits are set to indicate the diagnostic information supported by the 
*                                 wireless network interface.
*/
static int32_t wifi_wext_get_diagnostic_caps(const XWifiIfName ifName, uint32_t * const diagnosticTypes)
{
    int res;

	WIFIH_ENTER();

    /* Updated all the supported diagnostics types here, but at present supported only RSSI */
	*diagnosticTypes = XWIFI_DIAGNOSTIC_TYPE_RSSI;

	res = 0;

    WIFIH_EXIT((res));
    return res;
}

/**
*   @brief This function returns the set of diagnostic information from the wireless network interface
*   @prerequisite - the wifi interface is not powered off
*   @param[in] ifName - name of the wifi interface
*   @param[in] diagnosticType - one of the XWIFI_DIAGNOSTIC_TYPE_* constant, specifying the diagnostic
*                               information to be retrieved.
*   @param[out] diagnosticData - XWifiDiagnosticData pointer to the diagnostic retrieved.
*/
static int32_t wifi_wext_get_diagnostic(const XWifiIfName ifName, const uint32_t diagnosticType, XWifiDiagnosticData * const diagnosticData)
{
    int32_t res;
    struct iwreq req;
    struct iw_statistics stats;
        
    WIFIH_ENTER();

    memset(&stats,0,sizeof(struct iw_statistics));
    memset(&req,0,sizeof(struct iwreq));

    req.u.data.pointer = (caddr_t)&stats;
    req.u.data.length = sizeof(struct iw_statistics);
    req.u.data.flags = 1;

    res = wifi_wext_ioctl(wextData.sockFd,ifName, SIOCGIWSTATS, &req);
    if(!res)
    {
        /* SIOCGIWSTATS is successful. Get the signal strength */
        if (diagnosticType == XWIFI_DIAGNOSTIC_TYPE_RSSI)
        {
            diagnosticData->u.rxSignalLevel = wifi_get_normalized_signal_strength((int16_t)stats.qual.level);
            WIFIH_INFO(("Driver SignalStrength[%d dBm] => MonotonicValue[%d]",
                        (int8_t)stats.qual.level,diagnosticData->u.rxSignalLevel)); 
        }
        else
        {
            WIFIH_INFO(("Unsupported diagnosticType[%08X] !!",diagnosticType));

            res = -1;
        }
    }
    else
    {
        WIFIH_INFO(("SIOCGIWSTATS Failed! errno[%d]",errno));
    }

    WIFIH_EXIT((res));
    return res;
}
    
static void ascii_to_hex(char *source, char *dest)
{
    unsigned char shift = 1;
    while(*source)
    {
        if(*source >= '0' && *source <= '9')
        {
            *dest |= (*source - 0x30);
        }
        else if(*source >= 'A' && *source <= 'F')
        {
            *dest |= (*source - 0x37);
        }
        else if(*source >= 'a' && *source <= 'f')
        {
            *dest |= (*source - 0x57);
        }
        else
        {
            //invalid character, just return
            return;
        }

        
        if(shift)
        {
            *dest <<= 4;            
           
        }
        else
        {
            dest++;
        }

        
        
        shift ^= 1;
        source++;
    }
    
}

static int32_t Is_hexAsciiBuffer(char *source, uint32_t len)
{
    uint32_t idx = 0;
    
    while((source[idx] != 0) && (idx <= len))
    {
        if((source[idx] >= '0' && source[idx] <= '9') || \
           (source[idx] >= 'A' && source[idx] <= 'F') || \
           (source[idx] >= 'a' && source[idx] <= 'f'))
        {
            idx++;
        }
        else
        {
            WIFIH_INFO(("Invalid [%c]",source[idx]));
            /* invalid character, just return */
            return -1;
        }
    }

    return 0;
}

static void hex_to_ascii(char *source, char *dest, int srcLength)
{
    int i;
    int ui32Count;
    char c;
    ui32Count = 0;
   
    for(i = 0; i < srcLength; i++)
    {        
        c = ((source[i] & 0xF0) >> 4);
      
        if(c >= 0 && c<= 9)
        {
            c += 0x30;
        }
        else if(c >= 0xA && c <= 0xF)
        {
            c += 0x37;
        }

        dest[ui32Count++] = c;
     
        c = source[i] & 0x0F;
        if(c >= 0 && c<= 9)
        {
            c += 0x30;
        }
        else if(c >= 0xA && c <= 0xF)
        {
            c += 0x37;
        }

       
        dest[ui32Count++] = c;
    }
}

static int32_t wifi_wext_iwpriv_get_command(const XWifiIfName ifName, char * pcommand, uint32_t len)
{
    int32_t res;
    struct iwreq wextReq;

    WIFIH_ENTER_E();

    memset(&wextReq,0,sizeof(struct iwreq));
	wextReq.u.data.pointer  = pcommand;
	wextReq.u.data.length   = len;
	wextReq.u.data.flags    = 0x15;
	if(wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_CONN, &wextReq) < 0) 
	{
		WIFIH_INFO(("ioctl \"iwpriv %s show %s\" failed errno[%s]",
		             ifName, pcommand,strerror(errno)));
		res = -1;
	}
	else
	{
        WIFIH_INFO(("ioctl \"iwpriv %s show %s\" => [%s]",
		             ifName, pcommand,pcommand));
		res = 0;             
	}
	
    WIFIH_EXIT_E(res);
    return res;
}

static int32_t wifi_wext_iwpriv_set_command(const XWifiIfName ifName, char * pcommand, uint32_t len)
{
    int32_t res;
    struct iwreq wextReq;

    WIFIH_ENTER_E();

    memset(&wextReq,0,sizeof(struct iwreq));
	
	wextReq.u.data.pointer  = pcommand;
	wextReq.u.data.length   = len;
	wextReq.u.data.flags    = 0x15;
	if(wifi_wext_ioctl(wextData.sockFd,ifName, CELENO_PRIV_SET_VAR, &wextReq) < 0) 
	{
		WIFIH_INFO(("ioctl \"iwpriv %s set %s\" failed errno[%s]",
		             ifName, pcommand,strerror(errno)));
	}
	else
	{
        WIFIH_INFO(("ioctl \"iwpriv %s set %s\" success",
		             ifName, pcommand));
		res = 0;             
	}
	
    WIFIH_EXIT_E(res);
    return res;
}
#ifdef __cplusplus
};
#endif


