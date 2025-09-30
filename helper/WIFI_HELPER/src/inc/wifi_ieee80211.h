#ifndef WIFI_IEEE80211_H_
#define WIFI_IEEE80211_H_


/* Macros to represent IEEE 802.11 Information elements */


#define WIFI_IE_ID_SSID             0
#define WIFI_IE_DS_PARAMS           3
#define WIFI_IE_RSN                 48
#define WIFI_IE_WPA                 221
#define WIFI_IE_SUPPORTED_RATES     1
#define WIFI_IE_EXT_SUPP_RATES      50


/* MLME Enumerations */
#define DOT11_BSSTYPE_INFRASTRUCTURE            0       /* d11 infrastructure */
#define DOT11_BSSTYPE_INDEPENDENT               1       /* d11 independent */
#define DOT11_BSSTYPE_ANY                       2       /* d11 any BSS type */
#define DOT11_SCANTYPE_ACTIVE                   0       /* d11 scan active */
#define DOT11_SCANTYPE_PASSIVE                  1       /* d11 scan passive */



#endif /*WIFI_IEEE80211_H_ */

