/*
    Copyright (c) NDS Limited 2008
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/** 
 

<h2>File xSBConfig interface </h2>
 
*/

#ifndef XCFG_H_
#define XCFG_H_

/**
 @defgroup Config_Func  xSBConfig interface
 @{
*/
 
/** @brief WifiStandard Wifi standard 
*/
typedef enum _WifiStandard
{
		WIFI_802_11_A,			/*!< @brief Wifi standard 802.11a */
		WIFI_802_11_B,			/*!< @brief Wifi standard 802.11b */
		WIFI_802_11_G			/*!< @brief Wifi standard 802.11g */
} WifiStandard;

/** @brief EncryptionMode Encryption type 
*/
typedef enum _EncryptionMode
{
		WIFI_WEP,			/*!< @brief WEP encryption */
		WIFI_WPA			/*!< @brief WPA encryption */
} EncryptionMode;


/** @brief storage_volume_info volume information 
*/
struct storage_volume_info
{
	int volume_type;							/*!< @brief volume type */
	char volume_name[32];						/*!< @brief null terminated string containing the volume name */
	XI64 volume_size;							/*!< @brief total volume size in kbytes */
	XI64 volume_free_size;					/*!< @brief free volume size in kbytes*/
};

/** @brief eth_info wired ethernet information 
*/
typedef struct _eth_info
{
	unsigned char addrMAC[6];					/*!< @brief string containing the MAC address of the xSB ethernet interface */
	Boolean if_status;							/*!< @brief TRUE if interface is up. FALSE if interface is down */
	struct sockaddr_in xSB_Adress;				/*!< @brief xSB IP address.	The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in netmask;					/*!< @brief xSB Sub Network mask address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in defaultGateway;			/*!< @brief default gateway address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in primaryDNS;				/*!< @brief primary DNS address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in secondaryDNS;			/*!< @brief secondary DNS address. The sockaddr_in structure is defined in the POSIX standard. */
}eth_info;

/** @brief wifi_info wifi information 
*/
typedef struct _wifi_info
{
	unsigned char adrMAC[6];					/*!< @brief string containing the MAC address of the xSB ethernet interface */
	Boolean if_status;							/*!< @brief TRUE if interface is up. FALSE if interface is down */
	struct sockaddr_in xSB_Adress;				/*!< @brief xSB IP address.	The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in netmask;					/*!< @brief xSB Sub Network mask address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in defaultGateway;			/*!< @brief default gateway address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in primaryDNS;				/*!< @brief primary DNS address. The sockaddr_in structure is defined in the POSIX standard. */
	struct sockaddr_in secondaryDNS;			/*!< @brief secondary DNS address. The sockaddr_in structure is defined in the POSIX standard. */
	char wifi_SSID[32];							/*!< @brief null terminated string conating the SSID the wifi is connected to. */
	int wifi_channel_number;					/*!< @brief channel number of the connection. */
	WifiStandard wifi_standard;					/*!< @brief wifi standard. See @link Config_Func WifiStandard @endlink */
	EncryptionMode wifi_encryption_mode;		/*!< @brief encryption mode. See @link Config_Func EncryptionMode @endlink */
	unsigned char WEP_key[16];					/*!< @brief null terminated string containing the WEP key */
	char WPA_PSK[32];							/*!< @brief null terminated string containing the WPA pre-shared key */
}wifi_info;

/** @brief xSBConfig xSB configuration 
*/
typedef struct _xSBConfig
{
	char	xSBHostname[32];					/*!< @brief null terminated string containing the xSB host name */
	char	xSBVendorName[32];					/*!< @brief null terminated string containing the xSB vendor name */
	char	xSBSerialNumber[32];				/*!< @brief null terminated string containing the xSB serial number */
	char    xSBHardwareVersion[32];				/*!< @brief null terminated string containing the xSB hardware version */
	char    xSBSoftwareVersion[32];				/*!< @brief null terminated string containing the xSB software version */
	char    xSBUpdateServer[256];				/*!< @brief null terminated string containing the URI of the update server */
	eth_info einfo;						/*!< @brief structure containing the wired ehernet information. See @link Config_Func eth_info @endlink */
	wifi_info winfo;						/*!< @brief structure containing the wifi information. See @link Config_Func wifi_info @endlink */
	int nb_storage_volume;						/*!< @brief number of storage available in the xSB. The maximum number of volume is 8 */
	struct storage_volume_info svol_info[8];	/*!< @brief array of structure containing the volume info */
} xSBConfig;


/**  @brief Retrieve the xSB configuration.
  *  @param[out] axSBConfig structure containing the xSB configuration. See @link Config_Func xSBConfig @endlink for xSB configuration values
  *  @return 0 if OK
  *  @return -1 if failed.
  */
int getxSBConfig(xSBConfig *axSBConfig);

/** @} */ 
/***************************************************************************************************/

#endif /* XCFG_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
