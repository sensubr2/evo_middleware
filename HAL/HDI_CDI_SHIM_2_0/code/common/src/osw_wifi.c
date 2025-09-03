/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name     :  HDI to CDI Conversion Layer
*  File Name                  :  osw_wifi.c
*  Author                      :  vedhanayagamg
*  Originated                 :  11/Nov/2011
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vedhanayagamg $$Date:   11 11 2011   $*
******************************************************************************/
/*
CQ=>ULive00889950-USB-WiFi interface support in SHIM 2.0 v2.42
CQ=>ULive01136791-shim is not posting USB MSD hot plug event to higher layers in particular scenario v2.45 (used this cq to comment the xwifi_close_event_queue() when wifi device is powered off)
CQ=>ULive01254057 -USB HDD detection is taking more time [20sec in huawei with same HDD 55 sec in 7111] than compared to Huawei v2.60 (added sleep)
CQ=>ULive01266382 => Wifi FD related  changes to be brought on main 2.71
CQ=>ULive01276098 :CLONE of 1272427 => Retrieve the SSID & BSSID information of the AP with which the wireless interface is enrolled.  2.84
Added proper return value while reporting the failure of xwifi_get_capabilities function call --> used CQ ULive01281952 - v2.91
CQ=>ULive01282446 - NDS:No networks are detected and listed on connecting 2 dongles to the STB -v2.95
CQ=>ULive01296686Get the signal strength of the AP in a wifi network.CI_236
CQ=>ULive01296686 - Get the signal strength of the AP in a wifi network. CI_244
CQ=>ULive01296686 - Get the signal strength of the AP in a wifi network. Added a check if version greater than 4 CI_248
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254
CQ=>ULive01254835 - Wifi_Access_Point_Configuration CI_266
CQ=>ULive02062095 -[Wi-Fi] WPS PBC method wi-fi connectivity mode is not working CI_460
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_507
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
CQ=>ULive02391702-Evo_Middleware MHCore PreRelease-Wifi is not working - AJS internal wifi
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
*/
#ifdef STBS
#include <stdio.h>              /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif
#include "ucos.h"
#include "osw_iface.h"
#include "osw_wifi.h"
#include "shim_debug.h"
#include "common.h"
#include "hditype.h"
#include "hdivideo.h"


#ifdef SHIM_CONFIG_WIFI_SUPPORT
#include "ucos.h"
#include "drvinit.h"
#include <net/if.h>
#include "nds/xwifi.h"
#include "nds/xnet.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
static int totalnumDevices;   /* to store the total number of devices attached to the Access Point */
static int totalDeniedDevices; /*to store the number of devices that are denied of Access Point*/
static bool fapConfigure; /*flag to indicate if AP configured is true or false*/
static XWifiMacAddress x_addr;
#endif /*SHIM_CONFIG_WIFI_AP_SUPPORT*/

#ifdef SHIM_GENIE_TOOL_SUPPORT
extern bool isgenie_PNP_CONNECT;
#endif

#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)
static int f_WiFiFifoReadFd   = -1;
static int f_WiFiFifoWriteFd  = -1;

int value_ptr_wifi;

HDI_STATUS SHIM_WiFi_WriteFifo (char acWiFi_Fifo_buf[]);
static HDI_STATUS SHIM_WiFi_ReadFifo ( char acWiFi_Fifo_buf[ ] );
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
extern OS_EVENT *power_sem;/*to close the HDMI device once the poll wakes up*/
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/

#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)
static int  SHIM_WiFi_OpenFifo( char *filename,int *read_fd, int *write_fd);
#endif

extern OSW_PNP_WIFI_INFO    gWifi;

/* Below datas are used to validate the coutry code for the Wifi restriction usign the DROID*/
#ifdef DROID_SUPPORT

extern char *gWifiDomain;
extern int gWifiChk;

#endif

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
extern UBYTE SHIM_GetSlotToUpdateWifiDevInfo(UBYTE device_number);
extern void SHIM_InitialiseWifiDevInfo(void);
extern UBYTE SHIM_GetWfiDevIndexByDevName(XWifiIfName wifi_dev_name);
#endif

extern HDI_STATUS OSW_wifi_notify();
int SHIM_OpenWiFiDevice(void);
void SHIM_PrintWifiEncryptionInfo(UBYTE encryption, UBYTE groupCiphers, UBYTE pairwiseCiphers, UBYTE authenticationSuite);
OSW_STATUS SHIMFormCoreUsbWifiEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);

#ifdef IVP_WIFI_DEBUG_WITH_PRINTF
#define USB_DBG(X,Y,...) printf("[%s %d] %s => ", __FILE__, __LINE__, __FUNCTION__); printf(__VA_ARGS__); printf("\n")
#endif /* IVP_WIFI_DEBUG_WITH_PRINTF */

OSW_STATUS SHIMFormCoreUsbWifiEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_PNP_WIFI_DEVICE_CAPS capabilities;
    OSW_STATUS retval = OSW_OK;
    int32_t errCode = 0;
    XWifiCapabilities tmpCapabilities;

    do
    {
        if (strlen((char*)devName->name) > MAX_INTERFACE_NAME_LEN)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"length of device name is more than 6!! : %d", strlen((char*)devName->name));
            break;
        }

        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);

        /*
                Here if we call OSW_WifiGetCapability failure will happen since gWiFi global is not updated yet and the API has
                dependancy on it. So directly calling helper APIs.
                Before calling we have added sleep since this sleep exist in OSW_WifiGetCapability() also.
                */

        sleep(2);

        errCode = xnet_if_set_flags(devName->name,XNET_INTERFACE_FLAG_UP);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xnet_if_set_flags  returned %d", errCode );
        if (errCode < 0)
        {
            retval = OSW_NOT_OK;
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xnet_if_set_flags operation failed");
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Calling xwifi_get_capabilities for [%s]", devName->name);

        memset(&tmpCapabilities,0,sizeof(XWifiCapabilities));

        errCode = xwifi_get_capabilities(devName->name, &tmpCapabilities);

        if (errCode != OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"other network device is Plugged!!");
            retval = OSW_NOT_OK;
            break;
        }
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Wifi device is Plugged!! device Name:(%s) (%s)",
            pnp_dev->bus.usb.device_name, devName->name);

        pnp_dev->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_WIFI;
    }while(FALSE);

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d", retval);

    return retval;
}

int SHIM_OpenWiFiDevice(void)
{
    int errCode = 0;
    uint32_t events_mask;

    /* Initialise the event queue */
    errCode = xwifi_open_event_queue(&gWifi.fd);

    if (errCode < 0
        || gWifi.fd < 0 )
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Failed to open wifi event queue, errCode[%d] errno:%d(%s) ", errCode, errno, strerror(errno));
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi device opened!wifi-fd[%d] ", gWifi.fd);

        /* Subscribe to wi-fi events */
        events_mask =   (
                     XWIFI_EVENT_SCAN_COMPLETED|
                     XWIFI_EVENT_CONNECTION_ESTABLISHED|
                     XWIFI_EVENT_CONNECTION_DROPPED |
                     XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL |
                     XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED |
                     XWIFI_EVENT_WPS_REGISTRATION_FAILED |
                     XWIFI_EVENT_WPS_INVALID_PIN
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
                    |
                     XWIFI_EVENT_AP_STA_ASSOCIATED |
                     XWIFI_EVENT_AP_STA_DISASSOCIATED
#endif  /*SHIM_CONFIG_WIFI_AP_SUPPORT*/
                    );
/*
<To Do>: XWIFI_EVENT_AP_STA_ASSOCIATED, XWIFI_EVENT_AP_STA_DISASSOCIATED
*/
        errCode = xwifi_subscribe_events(gWifi.fd, events_mask);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to subscribe wifi events queue, fd: %d, errno:%d(%s) ", gWifi.fd, errno, strerror(errno));
        }
        else
        {
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
         if( ( -1 == f_WiFiFifoReadFd ) && ( -1 == f_WiFiFifoWriteFd ) )
         {
                if((errCode =SHIM_WiFi_OpenFifo("/fifo/WiFi_fifo", &f_WiFiFifoReadFd,&f_WiFiFifoWriteFd))==-1)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create WiFiFifo, Error message :: %s (errno = %d) ",strerror(errno),errno);
                }
          }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Subscribed wifi events, fd: %d", gWifi.fd);
        }
    }

    return errCode;
}

void SHIM_PrintWifiEncryptionInfo(UBYTE encryption, UBYTE groupCiphers, UBYTE pairwiseCiphers, UBYTE authenticationSuite)
{
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* encryption */
    if(encryption & OSW_USB_WIFI_ENCRYPTION_NONE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[NONE]");
    }

    if(encryption & OSW_USB_WIFI_ENCRYPTION_UNSUPPORTED)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[UNSUPPORTED]");
    }

    if(encryption & OSW_USB_WIFI_ENCRYPTION_WEP64)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[WEP 64]");
    }

    if(encryption & OSW_USB_WIFI_ENCRYPTION_WEP128)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[WEP 128]");
    }

    if(encryption & OSW_USB_WIFI_ENCRYPTION_WPA)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[WPA]");
    }

    if(encryption & OSW_USB_WIFI_ENCRYPTION_WPA2)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"encryption[WPA2]");
    }

    /* groupCiphers */
    if(groupCiphers & OSW_USB_WIFI_CIPHER_SUITE_NONE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"groupCiphers[NONE]");
    }

    if(groupCiphers & OSW_USB_WIFI_CIPHER_SUITE_UNSUPPORTED)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"groupCiphers[UNSUPPORTED]");
    }

    if(groupCiphers & OSW_USB_WIFI_CIPHER_SUITE_TKIP)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"groupCiphers[TKIP]");
    }

    if(groupCiphers & OSW_USB_WIFI_CIPHER_SUITE_CCMP)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"groupCiphers[CCMP]");
    }

    /* pairwiseCiphers */
    if(pairwiseCiphers & OSW_USB_WIFI_CIPHER_SUITE_NONE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"pairwiseCiphers[NONE]");
    }

    if(pairwiseCiphers & OSW_USB_WIFI_CIPHER_SUITE_UNSUPPORTED)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"pairwiseCiphers[UNSUPPORTED]");
    }

    if(pairwiseCiphers & OSW_USB_WIFI_CIPHER_SUITE_TKIP)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"pairwiseCiphers[TKIP]");
    }

    if(pairwiseCiphers & OSW_USB_WIFI_CIPHER_SUITE_CCMP)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"pairwiseCiphers[CCMP]");
    }

    /* authenticationSuite */
    if(authenticationSuite & OSW_USB_WIFI_AUTHENTICATION_SUITE_NONE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"authenticationSuite[NONE]");
    }

    if(authenticationSuite & OSW_USB_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"authenticationSuite[UNSUPPORTED]");
    }

    if(authenticationSuite & OSW_USB_WIFI_AUTHENTICATION_SUITE_PSK)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"authenticationSuite[PSK]");
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}
#endif/*SHIM_CONFIG_WIFI_SUPPORT*/

OSW_STATUS OSW_WifiGetDeviceCapability(
                                        OSWIfName wifiInterfaceName,
                                        OSW_PNP_WIFI_DEVICE_CAPS *capabilities)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
#ifdef SHIM_CONFIG_WIFI_HELPER_VERSION
    uint32_t xwifidiagType=0;
#endif
    XWifiCapabilities tmpCapabilities;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        if (NULL == capabilities)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xnet_if_set_flags %s Up", wifiInterfaceName );

        /* This delay is required for time being until receive the Network Helper fix.
         otherwise the system lets network will be down in cold plug that leads unable to access the wifi device for power on etc,*/
        sleep(3);

        errCode = xnet_if_set_flags(wifiInterfaceName,XNET_INTERFACE_FLAG_UP);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xnet_if_set_flags  returned %d", errCode );
        if (errCode < 0)
        {
            errCode = OSW_NOT_OK;
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xnet_if_set_flags operation failed");
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Calling xwifi_get_capabilities for [%s]", wifiInterfaceName );

        errCode = xwifi_get_capabilities(wifiInterfaceName, &tmpCapabilities);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xwifi_get_capabilities returned [%d]", errCode );
        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"other network device is Plugged!!");
            errCode = OSW_NOT_OK;
            break;
        }

        capabilities->wifiStandards = tmpCapabilities.wifiStandards;
        capabilities->operatingModes = tmpCapabilities.operatingModes;
        capabilities->encryptionTypes = tmpCapabilities.encryptionTypes;
        capabilities->frequencyBands = tmpCapabilities.frequencyBands;
        capabilities->wpsConfigMethods = tmpCapabilities.wpsConfigMethods;

        capabilities->features = tmpCapabilities.features;
        capabilities->numWEP64KeysSupported = tmpCapabilities.numWEP64KeysSupported;
        capabilities->numWEP128KeysSupported = tmpCapabilities.numWEP128KeysSupported;
        capabilities->estimatedScanTime = tmpCapabilities.estimatedScanTime;
        capabilities->estimatedConnectTime = tmpCapabilities.estimatedConnectTime;

        memcpy(capabilities->UUID, tmpCapabilities.UUID, sizeof(tmpCapabilities.UUID));

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }
        gWifi.wifi_dev_info[wifi_dev_idx].features = tmpCapabilities.features;
        gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes = tmpCapabilities.operatingModes;

#if (SHIM_CONFIG_WIFI_HELPER_VERSION>4)
        gWifi.wifi_dev_info[wifi_dev_idx].features = capabilities->features;
        if(gWifi.wifi_dev_info[wifi_dev_idx].features&OSW_WIFI_FEATURE_DIAGNOSTICS)
        {
            errCode=OSW_WifiGetDiagnosticCaps(wifiInterfaceName,&xwifidiagType);
            if(errCode<0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xifi_get_diagnostics_caps failed");
                errCode = OSW_NOT_OK;
                break;
            }
            else
            {
                gWifi.wifi_dev_info[wifi_dev_idx].dianosticsType = xwifidiagType;
            }
        }
#endif
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "WiFi Capabilities-Standards[%d] operatingModes[%d] Encryptions[%d] FreqBands[%d] WPSConfigMethods[%d]",
           capabilities->wifiStandards,
           capabilities->operatingModes,
           capabilities->encryptionTypes,
           capabilities->frequencyBands,
           capabilities->wpsConfigMethods);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "WiFi Capabilities-features[%d] numWEP64KeysSupported[%d] numWEP128KeysSupported[%d] UUID[%s] estimatedScanTime[%d] estimatedConnectTime[%d]",
           capabilities->features,
           capabilities->numWEP64KeysSupported,
           capabilities->numWEP128KeysSupported,
           capabilities->UUID,
           capabilities->estimatedScanTime,
           capabilities->estimatedConnectTime);
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiScanRequest(OSWIfName wifiInterfaceName, UBYTE band)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"band[%d]",band);

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        /* Frequency band input parameter validation is not required..WIFI_HELPER will take care */
        if (FALSE == gWifi.scan_requested)
        {
            errCode =  xwifi_scan_request(wifiInterfaceName, (uint8_t) band);

            if (errCode < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to request a scan for wifi device, errno:%d(%s)", errno, strerror(errno));
                errCode = OSW_NOT_OK;
                break;
            }
            else
            {
                gWifi.scan_requested = TRUE;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Scan is already in progress");
            break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiAbortScanRequest(OSWIfName wifiInterfaceName)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        if(TRUE == gWifi.scan_requested)
        {
            errCode =  xwifi_abort_scan_request(wifiInterfaceName);

            if (errCode < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to request a abort scan for wifi device, errno:%d(%s)", errno, strerror(errno));
                errCode = OSW_NOT_OK;
                break;
            }
            else
            {
                gWifi.scan_requested = FALSE;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Scanning in progress");
            break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGetNumScanResultEntries(
                                            OSWIfName wifiInterfaceName,
                                            ULONG *numEntries)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    uint32_t tmpNumEntries;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        errCode =  xwifi_get_num_scan_result_entries(wifiInterfaceName, &tmpNumEntries);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get num of scan result entries for wifi device, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
        gWifi.scan_requested = FALSE;
        gWifi.num_scan_entries = tmpNumEntries;
        *numEntries = tmpNumEntries;

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"scan result entries for wifi device, wifi[%s],numEntries[%d]", wifiInterfaceName,tmpNumEntries);
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGetScanResults(
                                    OSWIfName wifiInterfaceName,
                                    ULONG ap_index,
                                    OSW_PNP_WIFI_SCAN_INFO *scanInfo)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE encryptionIndex;
    XWifiScanInfo tmpscanInfo;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        if (ap_index >= gWifi.num_scan_entries
            && (gWifi.num_scan_entries > 0))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid AP index is passed. apIndex[%d]", ap_index);
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        errCode =  xwifi_scan_retrieve_results(wifiInterfaceName, (uint32_t) ap_index, &tmpscanInfo);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get scan results for wifi device, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi[%s] AP Index[%d] SSID[%s] BSSID[%02x:%02x:%02x:%02x:%02x:%02x]",
                    wifiInterfaceName,
                    ap_index,
                    tmpscanInfo.AP.SSID,
                    tmpscanInfo.AP.BSSID[0],
                    tmpscanInfo.AP.BSSID[1],
                    tmpscanInfo.AP.BSSID[2],
                    tmpscanInfo.AP.BSSID[3],
                    tmpscanInfo.AP.BSSID[4],
                    tmpscanInfo.AP.BSSID[5]);

        memcpy(scanInfo->AP.SSID, tmpscanInfo.AP.SSID, sizeof (OSW_PNP_WIFI_SSID));
        memcpy(scanInfo->AP.BSSID, tmpscanInfo.AP.BSSID, sizeof (OSW_PNP_WIFI_MAC_ADDRESS));

        scanInfo->APInfo.primaryChannel =  tmpscanInfo.APInfo.primaryChannel;
        scanInfo->APInfo.standards  = tmpscanInfo.APInfo.standards;
        scanInfo->APInfo.operatingMode = tmpscanInfo.APInfo.operatingMode;
        scanInfo->APInfo.rxSignalLevel =  tmpscanInfo.APInfo.rxSignalLevel;
        scanInfo->APInfo.hasWpsInfo =  tmpscanInfo.APInfo.hasWpsInfo;

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"standard: 802_11_A[%d] 802_11_B[%d] 802_11_G[%d] 802_11_N[%d]",
                    (scanInfo->APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_A),
                    (scanInfo->APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_B) >> 1,
                    (scanInfo->APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_G) >> 2,
                    (scanInfo->APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_N) >> 3);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"operatingMode: MANAGED[%d] MASTER[%d]",
                    (scanInfo->APInfo.operatingMode == OSW_USB_WIFI_OPERATING_MODE_MANAGED) ? 1 : 0,
                    (scanInfo->APInfo.operatingMode == OSW_USB_WIFI_OPERATING_MODE_MASTER ) ? 1 : 0);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AP Info: channel[%d] std[%d] oprMode[%d] rxSignalLevel[%d] hasWpsInfo[%d]",
            tmpscanInfo.APInfo.primaryChannel,
            tmpscanInfo.APInfo.standards,
            tmpscanInfo.APInfo.operatingMode,
            tmpscanInfo.APInfo.rxSignalLevel,
            tmpscanInfo.APInfo.hasWpsInfo);

        memcpy(scanInfo->APInfo.regulatoryDomain, tmpscanInfo.APInfo.regulatoryDomain, OSW_PNP_WIFI_AP_REGULATORY_DOMAIN_LENGTH);

        for (encryptionIndex = 0; encryptionIndex < XWIFI_MAX_NUM_ENCRYPTIONS; ++encryptionIndex)
        {
            scanInfo->APInfo.encryptions[encryptionIndex].encryptionType = tmpscanInfo.APInfo.encryptions[encryptionIndex].encryptionType;
            scanInfo->APInfo.encryptions[encryptionIndex].groupCiphers = tmpscanInfo.APInfo.encryptions[encryptionIndex].groupCiphers;
            scanInfo->APInfo.encryptions[encryptionIndex].pairwiseCiphers = tmpscanInfo.APInfo.encryptions[encryptionIndex].pairwiseCiphers;
            scanInfo->APInfo.encryptions[encryptionIndex].authenticationSuite = tmpscanInfo.APInfo.encryptions[encryptionIndex].authenticationSuite;

            SHIM_PrintWifiEncryptionInfo(
                scanInfo->APInfo.encryptions[encryptionIndex].encryptionType,
                scanInfo->APInfo.encryptions[encryptionIndex].groupCiphers,
                scanInfo->APInfo.encryptions[encryptionIndex].pairwiseCiphers,
                scanInfo->APInfo.encryptions[encryptionIndex].authenticationSuite);

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AP encr: index[%d] encryptionType[%d] groupCiphers[%d] pairwiseCiphers[%d] authSuite[%d]",
                encryptionIndex,
                tmpscanInfo.APInfo.encryptions[encryptionIndex].encryptionType,
                tmpscanInfo.APInfo.encryptions[encryptionIndex].groupCiphers,
                tmpscanInfo.APInfo.encryptions[encryptionIndex].pairwiseCiphers,
                tmpscanInfo.APInfo.encryptions[encryptionIndex].authenticationSuite);
        }

        if (1 == tmpscanInfo.APInfo.hasWpsInfo)
        {
            scanInfo->APInfo.wpsInfo.wpsState = tmpscanInfo.APInfo.wpsInfo.wpsState;
            scanInfo->APInfo.wpsInfo.isAPLocked = tmpscanInfo.APInfo.wpsInfo.isAPLocked;
            scanInfo->APInfo.wpsInfo.isRegistrarActive = tmpscanInfo.APInfo.wpsInfo.isRegistrarActive;

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS Info:state[%d] isApLocked[%d] isRegActive[%d]",
                tmpscanInfo.APInfo.wpsInfo.wpsState,
                tmpscanInfo.APInfo.wpsInfo.isAPLocked,
                tmpscanInfo.APInfo.wpsInfo.isRegistrarActive);

            if (1 == tmpscanInfo.APInfo.wpsInfo.isRegistrarActive)
            {
                scanInfo->APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType =tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
                scanInfo->APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod = tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod;
                scanInfo->APInfo.wpsInfo.wpsRegistrar.rfBands = tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.rfBands;
                scanInfo->APInfo.wpsInfo.wpsRegistrar.isUUID = tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.isUUID;

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS PinType[%d] ConfigMethod[%d] rfBands[%d] isUUID[%d]",
                    tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType,
                    tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod,
                    tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.rfBands,
                    tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.isUUID);

                if (1 == tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.isUUID)
                {
                    memcpy(scanInfo->APInfo.wpsInfo.wpsRegistrar.UUID,
                            tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.UUID,
                            sizeof(OSW_PNP_WIFI_UUID));

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS UUID[%s]", tmpscanInfo.APInfo.wpsInfo.wpsRegistrar.UUID);
                }
            }
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiConnectAp(
                                OSWIfName wifiInterfaceName,
                                OSW_PNP_WIFI_AP *wifiAp,
                                OSW_PNP_WIFI_AP_CONNECT *encryptionInfo)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiAP tmpWifiAp;
    XWifiConnect tmpWifiApConnect;
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if((NULL == wifiAp )|| (NULL == encryptionInfo) || (NULL == wifiInterfaceName))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        /*to do: Wireless network interface is configured in STA mode ??*/
        memcpy(tmpWifiAp.SSID, wifiAp->SSID, sizeof (OSW_PNP_WIFI_SSID));
        memcpy(tmpWifiAp.BSSID, wifiAp->BSSID, sizeof (OSW_PNP_WIFI_MAC_ADDRESS));

        memset(&tmpWifiApConnect, 0, sizeof(tmpWifiApConnect));
        memcpy(&tmpWifiApConnect, encryptionInfo, sizeof(XWifiConnect));

        errCode = xwifi_connect(wifiInterfaceName,&tmpWifiAp,&tmpWifiApConnect);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to connect wifi AP SSID[%s] BSSID[%s], errno:%d(%s)", wifiAp->SSID, wifiAp->BSSID, errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiDisconnectAp(OSWIfName wifiInterfaceName)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        errCode = xwifi_disconnect(wifiInterfaceName);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to disconnect wifi AP, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;

#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGetApConnectionInfo(OSWIfName  wifiInterfaceName,OSW_PNP_WIFI_AP*  ApConnectionInfo)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    XWifiAP tmpWifiAp;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        errCode = xwifi_get_connection_info(wifiInterfaceName,&tmpWifiAp);

        if(errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get connect AP info  errno:%d(%s)",  errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }

        memcpy(ApConnectionInfo->BSSID,tmpWifiAp.BSSID,sizeof(XWifiMacAddress));
        memcpy(ApConnectionInfo->SSID,tmpWifiAp.SSID,sizeof(XWifiSSID));
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return FEATURE_NOT_SUPPORTED;
#endif
}

OSW_STATUS OSW_WifiGetApConnectionInfoEx (OSWIfName wifiInterfaceName, OSW_PNP_WIFI_CONNECTION_INFO* ApConnectionInfoEx)
{
#if defined(SHIM_CONFIG_WIFI_AP_FREQ_BAND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)
        int32_t errCode = OSW_OK;
        UBYTE encryptionIndex;
        XWifiConnectionInfo tmpWifiConnectionInfo;
        UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

        do
        {
            if (gWifi.fd < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
                errCode = OSW_NOT_OK;
                break;
            }

            if (NULL == wifiInterfaceName)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
                errCode = OSW_PARAMETER_ERROR;
                break;
            }

            wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

            if (INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
                errCode = OSW_NOT_OK;
                break;
            }

            errCode = xwifi_get_connection_info_Ex(wifiInterfaceName, &tmpWifiConnectionInfo);

            if (errCode < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get connect AP info  errno:%d(%s)",  errno, strerror(errno));
                errCode = OSW_NOT_OK;
                break;
            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(ApConnectionInfoEx->AP.BSSID,sizeof((ApConnectionInfoEx->AP.BSSID)),
                tmpWifiConnectionInfo.AP.BSSID, sizeof((tmpWifiConnectionInfo.AP.BSSID)));
            memcpy_s(ApConnectionInfoEx->AP.SSID, sizeof((ApConnectionInfoEx->AP.SSID)),
                tmpWifiConnectionInfo.AP.SSID, sizeof((tmpWifiConnectionInfo.AP.SSID)));
#else
            memcpy(ApConnectionInfoEx->AP.BSSID,
                tmpWifiConnectionInfo.AP.BSSID, sizeof((tmpWifiConnectionInfo.AP.BSSID)));
            memcpy(ApConnectionInfoEx->AP.SSID,
                tmpWifiConnectionInfo.AP.SSID, sizeof((tmpWifiConnectionInfo.AP.SSID)));
#endif


            ApConnectionInfoEx->APInfo.primaryChannel =  tmpWifiConnectionInfo.APInfo.primaryChannel;
            ApConnectionInfoEx->APInfo.standards  = tmpWifiConnectionInfo.APInfo.standards;
            ApConnectionInfoEx->APInfo.operatingMode = tmpWifiConnectionInfo.APInfo.operatingMode;
            ApConnectionInfoEx->APInfo.rxSignalLevel =  tmpWifiConnectionInfo.APInfo.rxSignalLevel;
            ApConnectionInfoEx->APInfo.hasWpsInfo =  tmpWifiConnectionInfo.APInfo.hasWpsInfo;
            ApConnectionInfoEx->APInfo.frequencyBand =  tmpWifiConnectionInfo.APInfo.frequencyBand;

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"standard: 802_11_A[%d] 802_11_B[%d] 802_11_G[%d] 802_11_N[%d]",
                        (tmpWifiConnectionInfo.APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_A),
                        (tmpWifiConnectionInfo.APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_B) >> 1,
                        (tmpWifiConnectionInfo.APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_G) >> 2,
                        (tmpWifiConnectionInfo.APInfo.standards & OSW_USB_WIFI_STANDARD_802_11_N) >> 3);

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"operatingMode: MANAGED[%d] MASTER[%d]",
                        (tmpWifiConnectionInfo.APInfo.operatingMode == OSW_USB_WIFI_OPERATING_MODE_MANAGED) ? 1 : 0,
                        (tmpWifiConnectionInfo.APInfo.operatingMode == OSW_USB_WIFI_OPERATING_MODE_MASTER ) ? 1 : 0);

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi[%s] SSID[%s] BSSID[%02x:%02x:%02x:%02x:%02x:%02x]",
                        wifiInterfaceName,
                        tmpWifiConnectionInfo.AP.SSID,
                        tmpWifiConnectionInfo.AP.BSSID[0],
                        tmpWifiConnectionInfo.AP.BSSID[1],
                        tmpWifiConnectionInfo.AP.BSSID[2],
                        tmpWifiConnectionInfo.AP.BSSID[3],
                        tmpWifiConnectionInfo.AP.BSSID[4],
                        tmpWifiConnectionInfo.AP.BSSID[5]);


            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AP Info: channel[%d] std[%d] oprMode[%d] rxSignalLevel[%d] hasWpsInfo[%d] frequencyBand[%d]",
                tmpWifiConnectionInfo.APInfo.primaryChannel,
                tmpWifiConnectionInfo.APInfo.standards,
                tmpWifiConnectionInfo.APInfo.operatingMode,
                tmpWifiConnectionInfo.APInfo.rxSignalLevel,
                tmpWifiConnectionInfo.APInfo.hasWpsInfo,
                tmpWifiConnectionInfo.APInfo.frequencyBand);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(ApConnectionInfoEx->APInfo.regulatoryDomain,
                sizeof((ApConnectionInfoEx->APInfo.regulatoryDomain)),
                tmpWifiConnectionInfo.APInfo.regulatoryDomain,
                sizeof((tmpWifiConnectionInfo.APInfo.regulatoryDomain)));
#else
            memcpy(ApConnectionInfoEx->APInfo.regulatoryDomain,
                tmpWifiConnectionInfo.APInfo.regulatoryDomain,
                sizeof((tmpWifiConnectionInfo.APInfo.regulatoryDomain)));
#endif

            for (encryptionIndex = 0; encryptionIndex < XWIFI_MAX_NUM_ENCRYPTIONS; ++encryptionIndex)
            {
                ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].encryptionType = tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].encryptionType;
                ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].groupCiphers = tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].groupCiphers;
                ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].pairwiseCiphers = tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].pairwiseCiphers;
                ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].authenticationSuite = tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].authenticationSuite;

                SHIM_PrintWifiEncryptionInfo(
                    ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].encryptionType,
                    ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].groupCiphers,
                    ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].pairwiseCiphers,
                    ApConnectionInfoEx->APInfo.encryptions[encryptionIndex].authenticationSuite);

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AP encr: index[%d] encryptionType[%d] groupCiphers[%d] pairwiseCiphers[%d] authSuite[%d]",
                    encryptionIndex,
                    tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].encryptionType,
                    tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].groupCiphers,
                    tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].pairwiseCiphers,
                    tmpWifiConnectionInfo.APInfo.encryptions[encryptionIndex].authenticationSuite);
            }

            if (1 == tmpWifiConnectionInfo.APInfo.hasWpsInfo)
            {
                ApConnectionInfoEx->APInfo.wpsInfo.wpsState = tmpWifiConnectionInfo.APInfo.wpsInfo.wpsState;
                ApConnectionInfoEx->APInfo.wpsInfo.isAPLocked = tmpWifiConnectionInfo.APInfo.wpsInfo.isAPLocked;
                ApConnectionInfoEx->APInfo.wpsInfo.isRegistrarActive = tmpWifiConnectionInfo.APInfo.wpsInfo.isRegistrarActive;

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS Info:state[%d] isApLocked[%d] isRegActive[%d]",
                    tmpWifiConnectionInfo.APInfo.wpsInfo.wpsState,
                    tmpWifiConnectionInfo.APInfo.wpsInfo.isAPLocked,
                    tmpWifiConnectionInfo.APInfo.wpsInfo.isRegistrarActive);

                if (1 == tmpWifiConnectionInfo.APInfo.wpsInfo.isRegistrarActive)
                {
                    ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType =tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
                    ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod = tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod;
                    ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.rfBands = tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.rfBands;
                    ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.isUUID = tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.isUUID;

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS PinType[%d] ConfigMethod[%d] rfBands[%d] isUUID[%d]",
                        tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType,
                        tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.wpsConfigMethod,
                        tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.rfBands,
                        tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.isUUID);

                    if (1 == tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.isUUID)
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        memcpy_s(ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.UUID,
                            sizeof((ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.UUID)),
                            tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.UUID,
                            sizeof((tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.UUID)));
#else
                        memcpy(ApConnectionInfoEx->APInfo.wpsInfo.wpsRegistrar.UUID,
                            tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.UUID,
                            sizeof((tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.UUID)));
#endif

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS UUID[%s]", tmpWifiConnectionInfo.APInfo.wpsInfo.wpsRegistrar.UUID);
                    }
                }
            }

        }while(0);

        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
        return errCode;
#else
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
        return FEATURE_NOT_SUPPORTED;
#endif

}

OSW_STATUS OSW_WifiGetApInfo(
                        OSWIfName wifiInterfaceName,
                        OSW_PNP_WIFI_MAC_ADDRESS  BSSIDAP,
                        OSW_PNP_WIFI_AP_INFO  *ApInfo)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiAPInformation tmpApInfo;
    int32_t errCode = OSW_OK;
    UBYTE encryptionIndex;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if((NULL == ApInfo) || (NULL == wifiInterfaceName))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"AP Info: scan_requested[%d]", gWifi.scan_requested);

        errCode = xwifi_get_access_point_info(wifiInterfaceName,BSSIDAP, &tmpApInfo);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to disconnect wifi AP, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }

        ApInfo->primaryChannel  = tmpApInfo.primaryChannel;
        ApInfo->standards   = tmpApInfo.standards;
        ApInfo->operatingMode = tmpApInfo.operatingMode;
        ApInfo->rxSignalLevel = tmpApInfo.rxSignalLevel;
        ApInfo->hasWpsInfo  = tmpApInfo.hasWpsInfo;

        for (encryptionIndex = 0; encryptionIndex < XWIFI_MAX_NUM_ENCRYPTIONS; ++encryptionIndex)
        {
            ApInfo->encryptions[encryptionIndex].encryptionType = tmpApInfo.encryptions[encryptionIndex].encryptionType;
            ApInfo->encryptions[encryptionIndex].groupCiphers = tmpApInfo.encryptions[encryptionIndex].groupCiphers;
            ApInfo->encryptions[encryptionIndex].pairwiseCiphers = tmpApInfo.encryptions[encryptionIndex].pairwiseCiphers;
            ApInfo->encryptions[encryptionIndex].authenticationSuite = tmpApInfo.encryptions[encryptionIndex].authenticationSuite;

            SHIM_PrintWifiEncryptionInfo(
                ApInfo->encryptions[encryptionIndex].encryptionType,
                ApInfo->encryptions[encryptionIndex].groupCiphers,
                ApInfo->encryptions[encryptionIndex].pairwiseCiphers,
                ApInfo->encryptions[encryptionIndex].authenticationSuite);
        }

        if (1 == tmpApInfo.hasWpsInfo)
        {
            ApInfo->wpsInfo.wpsState = tmpApInfo.wpsInfo.wpsState;
            ApInfo->wpsInfo.isAPLocked = tmpApInfo.wpsInfo.isAPLocked;
            ApInfo->wpsInfo.isRegistrarActive = tmpApInfo.wpsInfo.isRegistrarActive;

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS Info:state[%d] isApLocked[%d] isRegActive[%d]",
                ApInfo->wpsInfo.wpsState,
                ApInfo->wpsInfo.isAPLocked,
                ApInfo->wpsInfo.isRegistrarActive);

            if (1 == tmpApInfo.wpsInfo.isRegistrarActive)
            {
                ApInfo->wpsInfo.wpsRegistrar.wpsDevicePasswordType =tmpApInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType;
                ApInfo->wpsInfo.wpsRegistrar.wpsConfigMethod = tmpApInfo.wpsInfo.wpsRegistrar.wpsConfigMethod;
                ApInfo->wpsInfo.wpsRegistrar.rfBands = tmpApInfo.wpsInfo.wpsRegistrar.rfBands;
                ApInfo->wpsInfo.wpsRegistrar.isUUID = tmpApInfo.wpsInfo.wpsRegistrar.isUUID;

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS PinType[%d] ConfigMethod[%d] rfBands[%d] isUUID[%d]",
                    tmpApInfo.wpsInfo.wpsRegistrar.wpsDevicePasswordType,
                    tmpApInfo.wpsInfo.wpsRegistrar.wpsConfigMethod,
                    tmpApInfo.wpsInfo.wpsRegistrar.rfBands,
                    tmpApInfo.wpsInfo.wpsRegistrar.isUUID);

                if (1 == tmpApInfo.wpsInfo.wpsRegistrar.isUUID)
                {
                    memcpy(ApInfo->wpsInfo.wpsRegistrar.UUID,
                            tmpApInfo.wpsInfo.wpsRegistrar.UUID,
                            sizeof(OSW_PNP_WIFI_UUID));

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS UUID[%s]", tmpApInfo.wpsInfo.wpsRegistrar.UUID);
                }
            }
        }

        memcpy(ApInfo->regulatoryDomain, tmpApInfo.regulatoryDomain, OSW_PNP_WIFI_AP_REGULATORY_DOMAIN_LENGTH);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AP Info: std[%d] oprMode[%d] signalLevel[%d]",
            tmpApInfo.standards, tmpApInfo.operatingMode, tmpApInfo.rxSignalLevel);

        for (encryptionIndex = 0; encryptionIndex < XWIFI_MAX_NUM_ENCRYPTIONS; ++encryptionIndex)
        {
            SHIM_PrintWifiEncryptionInfo(
                ApInfo->encryptions[encryptionIndex].encryptionType,
                ApInfo->encryptions[encryptionIndex].groupCiphers,
                ApInfo->encryptions[encryptionIndex].pairwiseCiphers,
                ApInfo->encryptions[encryptionIndex].authenticationSuite);
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGetAPbandInfo(
                        OSWIfName wifiInterfaceName,
                        OSW_PNP_WIFI_MAC_ADDRESS  BSSIDAP,
                        UBYTE  *bandInfo)
{

#if defined(SHIM_CONFIG_WIFI_AP_FREQ_BAND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)

        int32_t errCode = OSW_OK;
        UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;
        XWifiAPInformationEx tmpApInfo = {{0}};

        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

        do
        {
            if(gWifi.fd < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
                errCode = OSW_NOT_OK;
                break;
            }

            if(NULL == wifiInterfaceName)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");
                errCode = OSW_PARAMETER_ERROR;
                break;
            }

            wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
            if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
                errCode = OSW_NOT_OK;
                break;
            }

            errCode = xwifi_get_access_point_info_ex(wifiInterfaceName,BSSIDAP, &tmpApInfo);
            if (errCode < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to disconnect wifi AP, errno:%d(%s)", errno, strerror(errno));
                errCode = OSW_NOT_OK;
                break;
            }
            *bandInfo = tmpApInfo.frequencyBand;
        }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* ((SHIM_CONFIG_WIFI_AP_FREQ_BAND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)) */
}


/*API to get the Diagnostic Capabilities which says if Feature Diagnostics RSSI or other type*/
OSW_STATUS OSW_WifiGetDiagnosticCaps(OSWIfName wifiInterfaceName,uint32_t *diagnosticType)
{
#if defined(SHIM_CONFIG_WIFI_SUPPORT)
#if (SHIM_CONFIG_WIFI_HELPER_VERSION>4)
    int32_t errCode = OSW_OK;
    uint32_t xwifidiagType=0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }
        if((NULL == diagnosticType) || (NULL == wifiInterfaceName))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"diagnosticType is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        errCode=xwifi_get_diagnostics_caps(wifiInterfaceName,&xwifidiagType);
        if(errCode<0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xifi_get_diagnostics_caps failed");
            errCode = OSW_NOT_OK;
            break;
        }
        *diagnosticType = xwifidiagType;
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Diagnostic FEATURE Not Supported  version:");
    return FEATURE_NOT_SUPPORTED;
#endif/*SHIM_CONFIG_WIFI_HELPER_VERSION*/
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return FEATURE_NOT_SUPPORTED;
#endif/*SHIM_CONFIG_WIFI_SUPPORT*/
}

/*To get the Diagnostics i.e Signal Strength*/
OSW_STATUS OSW_WifiGetDiagnostic(OSWIfName wifiInterfaceName,uint32_t diagnosticType, OSW_WIFI_DIAGNOSTIC_DATA *diagnosticData)
{
#if defined(SHIM_CONFIG_WIFI_SUPPORT)
#if (SHIM_CONFIG_WIFI_HELPER_VERSION>4)
    int32_t errCode = OSW_OK;
    XWifiDiagnosticData xwifidiagData;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        if(diagnosticType&gWifi.wifi_dev_info[wifi_dev_idx].dianosticsType)
        {
            errCode=xwifi_get_diagnostic(wifiInterfaceName,diagnosticType,&xwifidiagData);
            if(errCode<0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xifi_get_diagnostic failed");
                errCode = OSW_NOT_OK;
                break;
            }
            memcpy(diagnosticData,&xwifidiagData,sizeof(OSW_WIFI_DIAGNOSTIC_DATA));
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Signal strength is %d",diagnosticData->u.SignalLevel);
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Diagnostic type not supported");
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode = %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Diagnostic FEATURE Not Supported  version:");
    return FEATURE_NOT_SUPPORTED;
#endif/*SHIM_CONFIG_WIFI_HELPER_VERSION*/
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Wifi FEATURE Not Supported");
    return FEATURE_NOT_SUPPORTED;
#endif/*SHIM_CONFIG_WIFI_SUPPORT*/
}

OSW_STATUS OSW_WifiPowerControl(OSWIfName wifiInterfaceName, OSW_PNP_USB_WIFI_POWER_LEVEL powerState)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        /* commented;
        if SHIM will close the event queue when the device is powered off, then there is no device access will be performed.
        now wifi helper internally take respective action when the device is powered off..
        */
#if 0
        if (OSW_PNP_USB_WIFI_POWER_OFF == powerState)
        {
            xwifi_close_event_queue(gWifi.fd);
            gWifi.fd = -1;
        }
#endif

        if(gWifi.scan_requested == FALSE)
        {
            errCode = xwifi_power_control(wifiInterfaceName, (uint32_t) powerState);

            if (errCode < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to disconnect wifi AP, errno:%d(%s)", errno, strerror(errno));
                errCode = OSW_NOT_OK;
                break;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Scan is in progress");
            errCode = OSW_NOT_OK;
            break;
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiInterfaceConfigure(
                 OSWIfName         wifiInterfaceName,
                 OSW_PNP_WIFI_INTERFACE_CONFIG   interfaceConfig)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiInterfaceConfig         tmpInterfaceConfig;
    int32_t errCode = OSW_OK;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_WifiInterfaceConfigure wifiInterfaceName[%s] \n", wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_WifiInterfaceConfigure tmpInterfaceConfig.operatingMode=[%d] \n", tmpInterfaceConfig.operatingMode);
        /* wifi helper internally checks powerState is not ON */
        tmpInterfaceConfig.operatingMode =  interfaceConfig.operatingMode;
        memcpy (tmpInterfaceConfig.regulatoryDomain, interfaceConfig.regulatoryDomain, sizeof(tmpInterfaceConfig.regulatoryDomain));

        /* Populating the Wifi Domain to the global data structure that is getting passed to the Wifi Helper,and this data shall be
            used from DOID test case for the validation*/

#ifdef DROID_SUPPORT
        if(1 == gWifiChk)
        {
            gWifiDomain = (char *)malloc(WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char));
            memcpy (gWifiDomain, interfaceConfig.regulatoryDomain, WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char));

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfig.regulatoryDomain[0] = %c \n", interfaceConfig.regulatoryDomain[0]);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfig.regulatoryDomain[1] = %c \n", interfaceConfig.regulatoryDomain[1]);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfig.regulatoryDomain[2] = %c \n", interfaceConfig.regulatoryDomain[2]);

            gWifiChk = 0;
        }
#endif

        errCode = xwifi_interface_configure( wifiInterfaceName, tmpInterfaceConfig);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure wifi interface, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiInterfaceConfigureEx(
                 OSWIfName         wifiInterfaceName,
                 OSW_PNP_WIFI_INTERFACE_CONFIG_EX   interfaceConfigEx)
{
#if defined(SHIM_CONFIG_WIFI_ENHANCEMENT_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)

    XWifiInterfaceConfigEx         tmpinterfaceConfigEx = {{0}};;
    int32_t errCode = OSW_OK;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_WifiInterfaceConfigureEx wifiInterfaceName[%s] \n", wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_WifiInterfaceConfigureEx interfaceConfigEx.operatingMode=[%d] mesh roaming [%d] \n", interfaceConfigEx.operatingMode,interfaceConfigEx.roamingState);
        /* wifi helper internally checks powerState is not ON */
        tmpinterfaceConfigEx.operatingMode =  interfaceConfigEx.operatingMode;
        tmpinterfaceConfigEx.roamingState = interfaceConfigEx.roamingState;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s (tmpinterfaceConfigEx.regulatoryDomain,sizeof(tmpinterfaceConfigEx.regulatoryDomain), interfaceConfigEx.regulatoryDomain, sizeof(tmpinterfaceConfigEx.regulatoryDomain));
#else
        memcpy (tmpinterfaceConfigEx.regulatoryDomain, interfaceConfigEx.regulatoryDomain, sizeof(tmpinterfaceConfigEx.regulatoryDomain));
#endif

        /* Populating the Wifi Domain to the global data structure that is getting passed to the Wifi Helper,and this data shall be
            used from DOID test case for the validation*/

#ifdef DROID_SUPPORT
        if(1 == gWifiChk)
        {
            gWifiDomain = (char *)malloc(WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char));
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s (gWifiDomain, WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char), interfaceConfigEx.regulatoryDomain, WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char));
#else
            memcpy (gWifiDomain, interfaceConfig.regulatoryDomain, WIFI_REGULATORY_DOMAIN_LENGTH*sizeof(char));
#endif

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfigEx.regulatoryDomain[0] = %c \n", interfaceConfigEx.regulatoryDomain[0]);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfigEx.regulatoryDomain[1] = %c \n", interfaceConfigEx.regulatoryDomain[1]);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"interfaceConfigEx.regulatoryDomain[2] = %c \n", interfaceConfigEx.regulatoryDomain[2]);

            gWifiChk = 0;
        }
#endif
        errCode = xwifi_interface_configure_ex( wifiInterfaceName, tmpinterfaceConfigEx);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure wifi interface, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiInitiateWpsRegistration (
                        OSWIfName wifiInterfaceName,
                        OSW_PNP_WIFI_WPS_REGISTER *registerInfo)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
#ifndef SHIM_CONFIG_FEATURE_EXTENDED_WPS
    XWifiRegister tmpRegister;
#else
    XWifiRegisterEx tmpRegisterEx;
#endif
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if((NULL == registerInfo) || (NULL == wifiInterfaceName))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid input! NULL parameter");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        if (strlen((char*)registerInfo->devicePwd) > MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH
            || strlen((char*)registerInfo->UUID) > MAX_WIFI_UUID_LENGTH)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Check the WPS-devicePwd len(%d)(%d) UUID len(%d)",
                strlen((char*)registerInfo->devicePwd), registerInfo->devicePwdLength, strlen((char*)registerInfo->UUID));
        }
#ifndef SHIM_CONFIG_FEATURE_EXTENDED_WPS

        tmpRegister.deviceConfigMethod =  registerInfo->deviceConfigMethod;
        tmpRegister.devicePwdType       =  registerInfo->devicePwdType;
        tmpRegister.devicePwdLength    =  registerInfo->devicePwdLength;
        memcpy (tmpRegister.devicePwd, registerInfo->devicePwd, sizeof(registerInfo->devicePwd));
        memcpy (tmpRegister.UUID, registerInfo->UUID, sizeof(registerInfo->UUID));

        USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"WPS-ConfigMethod[%d] Type[%d] Pwd(%s) UUID(%s)",
                tmpRegister.deviceConfigMethod, tmpRegister.devicePwdType, registerInfo->devicePwd, registerInfo->UUID);

        errCode = xwifi_wps_initiate_registration(wifiInterfaceName, &tmpRegister);
#else
        tmpRegisterEx.deviceConfigMethod =  registerInfo->deviceConfigMethod;
        tmpRegisterEx.devicePwdType       =  registerInfo->devicePwdType;
        tmpRegisterEx.devicePwdLength    =  registerInfo->devicePwdLength;
        memcpy (tmpRegisterEx.devicePwd, registerInfo->devicePwd, sizeof(registerInfo->devicePwd));
        memcpy (tmpRegisterEx.UUID, registerInfo->UUID, sizeof(registerInfo->UUID));
        memset(tmpRegisterEx.SSID,0, sizeof(XWifiSSID));
        errCode = xwifi_wps_initiate_registration_ex(wifiInterfaceName,&tmpRegisterEx);
#endif
        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to register wifi-WPS, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */

}

OSW_STATUS OSW_WifiCancelWpsRegistration(
                        OSWIfName wifiInterfaceName)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Wifi Interface Name is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        errCode = xwifi_wps_cancel_registration( wifiInterfaceName );

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to cancel wifi-WPS, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGetWpsCredentials(
                        OSWIfName wifiInterfaceName,
                        OSW_PNP_WIFI_AP_CREDENTIALS *credentials)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiCredentials tmpCredentials;
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if(NULL == credentials)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"credentials is NULL");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        memset(&tmpCredentials,0,sizeof(tmpCredentials));
        errCode = xwifi_wps_get_credentials (wifiInterfaceName, &tmpCredentials);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get wifi-WPS credentials, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WPS AP SSID [%s]", tmpCredentials.AP.SSID);

        memcpy (credentials->AP.SSID, tmpCredentials.AP.SSID, sizeof(tmpCredentials.AP.SSID));
        memcpy (credentials->AP.BSSID, tmpCredentials.AP.BSSID, sizeof(tmpCredentials.AP.BSSID));   //OSW_PNP_WIFI_MAC_ADDRESS

        credentials->connectionKey.encryptionType = tmpCredentials.connectionKey.encryptionType;
        switch (tmpCredentials.connectionKey.encryptionType)
        {
            case XWIFI_ENCRYPTION_WPA:
            case XWIFI_ENCRYPTION_WPA2:
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Encryption Type: WPA");
                {
                    credentials->connectionKey.u.WPA.isAscii = tmpCredentials.connectionKey.u.WPA.isAscii;
                    credentials->connectionKey.u.WPA.wpaSelect.passPhrase.length = tmpCredentials.connectionKey.u.WPA.u.passphrase.length;

                    memcpy (credentials->connectionKey.u.WPA.wpaSelect.PSK,
                                    tmpCredentials.connectionKey.u.WPA.u.PSK,
                                    sizeof(tmpCredentials.connectionKey.u.WPA.u.PSK));
                    memcpy (credentials->connectionKey.u.WPA.wpaSelect.passPhrase.key,
                                    tmpCredentials.connectionKey.u.WPA.u.passphrase.key,
                                    sizeof(tmpCredentials.connectionKey.u.WPA.u.passphrase.key));
                }
                break;
            case XWIFI_ENCRYPTION_WEP64:
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Encryption Type: WEP64");
                    credentials->connectionKey.u.WEP64.auth_alg = tmpCredentials.connectionKey.u.WEP64.authAlg;
                    credentials->connectionKey.u.WEP64.defaultKeyIndex = tmpCredentials.connectionKey.u.WEP64.defaultKeyIndex;

                    memcpy (credentials->connectionKey.u.WEP64.key,
                                    tmpCredentials.connectionKey.u.WEP64.key,
                                    sizeof(tmpCredentials.connectionKey.u.WEP64.key));
                }
                break;

            case XWIFI_ENCRYPTION_WEP128:
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Encryption Type: WEP128");
                    credentials->connectionKey.u.WEP128.auth_alg = tmpCredentials.connectionKey.u.WEP128.authAlg;
                    credentials->connectionKey.u.WEP128.defaultKeyIndex = tmpCredentials.connectionKey.u.WEP128.defaultKeyIndex;

                    memcpy (credentials->connectionKey.u.WEP128.key,
                                    tmpCredentials.connectionKey.u.WEP128.key,
                                    sizeof(tmpCredentials.connectionKey.u.WEP128.key));
                }
                break;

            case XWIFI_ENCRYPTION_NONE:
            default:
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Encryption Type: None");
                break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

OSW_STATUS OSW_WifiGenerateWpsDevicePwd (
                        OSWIfName wifiInterfaceName,
                        OSW_PNP_WIFI_DEVICE_PASSWORD *devicePwd)
{
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiDevicePwd tmpPwd;
    int32_t errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == devicePwd)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid input! NULL parameter");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid wifi_dev_idx[%d]",wifi_dev_idx);
            errCode = OSW_NOT_OK;
            break;
        }

        errCode = xwifi_wps_generate_dev_pwd (wifiInterfaceName, &tmpPwd);

        if (errCode < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_wps_generate_dev_pwd, errno:%d(%s)", errno, strerror(errno));
            errCode = OSW_NOT_OK;
            break;
        }

        memset(devicePwd,0,MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
        memcpy(devicePwd,tmpPwd,MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PIN is genereated: [%s] out[%s]", tmpPwd, devicePwd);
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_SUPPORT) */
}

void OSW_wifi_main(void)
{

#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiEvent wifi_event;
    struct pollfd pollfds[2];
    int res,rval;
    unsigned int nfds =1;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    res = SHIM_OpenWiFiDevice();

    if (res != 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"WiFi device not opened!res[%d]", res);
        return;
    }

    else
    {
        /* setup poll structure to monitor POLLIN events */
           pollfds[0].fd        = gWifi.fd;
           pollfds[0].events   = POLLIN;
           pollfds[0].revents  = 0;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
           pollfds[1].fd        = f_WiFiFifoReadFd;
           pollfds[1].events  = POLLIN;
           pollfds[1].revents = 0;
           nfds =2;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi device opened! fd[%d]", gWifi.fd);
    }
#ifdef SHIM_GENIE_TOOL_SUPPORT
    if (!isgenie_PNP_CONNECT)
    {
        /* Don't post the event */
    }
    else
#endif
    {
        res=OSW_wifi_notify();
    }
    if(res!=0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Notification of device info failed!res[%d]", res );
    }
    while(1)
    {
        rval=poll(pollfds, nfds, -1);
#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)
            if(0 != (pollfds[1].revents & POLLIN))
                {
                    char acWiFi_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = {0};
                    HDI_STATUS usRetVal;
                    pthread_t tabledID = -1;
                  usRetVal = SHIM_WiFi_ReadFifo( acWiFi_Fifo_buf );
                     if(usRetVal != OK)
                     {
                         USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_WiFi_ReadFifo failed %d", usRetVal);
                     }
                 if( 0 == strcmp(acWiFi_Fifo_buf, SHIM_POLL_SUSPEND) )
                 {
                    int errCode = 0;
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi POLL SUSPEND");
                      xwifi_close_event_queue(gWifi.fd);

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
                        OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#ifdef UCOS_INTERFACE_EXTENSION
                    tabledID = OSThreadSelf();
                    OSThreadExit( tabledID, (void* )&value_ptr_wifi);
#else
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_wifi_main table ID not cleared need to enable UCOS_INTERFACE_EXTENSION");
#endif /* UCOS_INTERFACE_EXTENSION */
                    break;
                     }
                }
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        if(pollfds[0].revents == POLLIN  && pollfds[0].fd == gWifi.fd)
        {
            memset(&wifi_event,0,sizeof(XWifiEvent));
            res = xwifi_get_event(gWifi.fd, &wifi_event);

            if (res < 0 )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get wifi event, errno:%d(%s)", errno, strerror(errno));
                continue;
            }

            wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifi_event.ifName);

            if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_idx)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xwifi_get_event: fd[%d] event[%d] ifname[%s]", gWifi.fd, wifi_event.event, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name);

                switch(wifi_event.event)
                {
                    case XWIFI_EVENT_SCAN_COMPLETED:
                    {
                        if ((0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                            && (gWifi.scan_requested == TRUE))
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_SCAN_COMPLETED: notify to CORE!!");

                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_SCAN_COMPLETED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);

                            gWifi.scan_requested = FALSE;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"scan_Requested[%d]", gWifi.scan_requested);
                        }
                    }
                    break;

                    case XWIFI_EVENT_CONNECTION_ESTABLISHED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_CONNECTION_DROPPED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_CONNECTION_DROPPED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_CONNECTION_DROPPED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_WPS_REGISTRATION_FAILED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_WPS_INVALID_PIN:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_INVALID_PIN: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_INVALID_PIN, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_AP_STA_ASSOCIATED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(XWIFI_EVENT_AP_STA_ASSOCIATED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    case XWIFI_EVENT_AP_STA_DISASSOCIATED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED: notify to CORE!!");
                        if (0 == strcmp(wifi_event.ifName, gWifi.wifi_dev_info[wifi_dev_idx].wifi_interface_name))
                        {
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED, gWifi.wifi_dev_info[wifi_dev_idx].device_no);
                        }
                    }
                    break;

                    default:
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NO EVENT GENERATED");
                        break;
                } /* Switch (wifi_event.event) */
            }
        }
    }
   USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
    #endif
}

OSW_STATUS OSW_WifiApConfigure ( OSWIfName wifiInterfaceName, OSW_PNP_WIFI_AP_CONFIG config)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT

    int errCode = OSW_OK;
    int var = 0;

    XWifiAPConfig  x_config;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");
    if(gWifi.fd < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
        return OSW_NOT_OK;
    }
    /*Check for  XWIFI_OPERATING_MODE_MASTER*/
    x_config.apBroadcastSSID = config.apBroadcastSSID;
    x_config.apChannel       = config.apChannel;
    x_config.apStandard      = config.apStandard;

    x_config.apEncryption.authenticationSuite= config.apEncryption.authenticationSuite;
    x_config.apEncryption.encryptionType= config.apEncryption.encryptionType;
    x_config.apEncryption.groupCiphers=config.apEncryption.groupCiphers;
    x_config.apEncryption.pairwiseCiphers=config.apEncryption.pairwiseCiphers;

    memset((XWifiAPConfig *)&x_config.apConnectionKey,0,sizeof(x_config.apConnectionKey));
    x_config.apConnectionKey.encryptionType = config.apConnectionKey.encryptionType;

   if(config.apEncryption.encryptionType== OSW_USB_WIFI_ENCRYPTION_WEP64)
    {
        x_config.apConnectionKey.u.WEP64.authAlg=config.apConnectionKey.u.WEP64.auth_alg;
        x_config.apConnectionKey.u.WEP64.defaultKeyIndex=   config.apConnectionKey.u.WEP64.defaultKeyIndex;
        memcpy(config.apConnectionKey.u.WEP64.key,config.apConnectionKey.u.WEP64.key,sizeof(MAX_WIFI_NUM_WEP_KEYS));
    }
    if(config.apEncryption.encryptionType== OSW_USB_WIFI_ENCRYPTION_WPA || OSW_USB_WIFI_ENCRYPTION_WPA2)
    {
        x_config.apConnectionKey.u.WPA.isAscii = config.apConnectionKey.u.WPA.isAscii;
        x_config.apConnectionKey.u.WPA.u.passphrase.length = strlen((char *)config.apConnectionKey.u.WPA.wpaSelect.passPhrase.key);/*config.apConnectionKey.u.WPA.wpaSelect.passPhrase.length;*/
        memcpy(x_config.apConnectionKey.u.WPA.u.passphrase.key,config.apConnectionKey.u.WPA.wpaSelect.passPhrase.key,x_config.apConnectionKey.u.WPA.u.passphrase.length);
    }

    if(config.apEncryption.encryptionType==OSW_USB_WIFI_ENCRYPTION_WEP128)
    {
        x_config.apConnectionKey.u.WEP128.authAlg=config.apConnectionKey.u.WEP128.auth_alg;
        x_config.apConnectionKey.u.WEP128.defaultKeyIndex=   config.apConnectionKey.u.WEP128.defaultKeyIndex;
        memcpy(config.apConnectionKey.u.WEP128.key,config.apConnectionKey.u.WEP128.key,sizeof(MAX_WIFI_NUM_WEP_KEYS));
    }

    strcpy((char *)x_config.apWPSConfig.apPin,(char *)config.apWPSConfig.apPin);
    x_config.apWPSConfig.apPinLength=config.apWPSConfig.apPinLength;
    strcpy((char *)x_config.apWPSConfig.deviceName,(char *)config.apWPSConfig.deviceName);
    x_config.apWPSConfig.isAPLocked=config.apWPSConfig.isAPLocked;
    strcpy((char *)x_config.apWPSConfig.UUID,(char *)config.apWPSConfig.UUID);
    x_config.apWPSConfig.wpsConfigMethods= config.apWPSConfig.wpsConfigMethods;
    x_config.apWPSConfig.wpsState=config.apWPSConfig.wpsState;

    memset(x_config.apSSID,0,MAX_WIFI_SSID_LENGTH);
    memcpy(x_config.apSSID,config.apSSID,MAX_WIFI_SSID_LENGTH);

    if (NULL == wifiInterfaceName)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
        errCode = OSW_PARAMETER_ERROR;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Configuring Access Point to encryption :%d",x_config.apEncryption.encryptionType);

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Changed to 0x20 OSW_WifiApConfigurex_config.apEncryption.encryptionType = %d", x_config.apEncryption.encryptionType);

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apStandard = %d", x_config.apStandard);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apChannel = %d", x_config.apChannel);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apSSID  = %s", x_config.apSSID );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apBroadcastSSID = %d", x_config.apBroadcastSSID);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Changed to 0x10 OSW_WifiApConfigure x_config.apEncryption.encryptionType = %d", x_config.apEncryption.encryptionType);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apEncryption.groupCiphers = %d", x_config.apEncryption.groupCiphers);

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apEncryption.pairwiseCiphers = %d", x_config.apEncryption.pairwiseCiphers);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apEncryption.authenticationSuite = %d", x_config.apEncryption.authenticationSuite);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apConnectionKey.encryptionType = %d", x_config.apConnectionKey.encryptionType);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apConnectionKey.u.WPA.isAscii  = %d", x_config.apConnectionKey.u.WPA.isAscii );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apConnectionKey.u.WPA.u.passphrase.key = %s", x_config.apConnectionKey.u.WPA.u.passphrase.key);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apConnectionKey.u.WPA.u.passphrase.length  = %d", x_config.apConnectionKey.u.WPA.u.passphrase.length );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.wpsConfigMethods  = %d", x_config.apWPSConfig.wpsConfigMethods);

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure  x_config.apWPSConfig.wpsState  = %d",  x_config.apWPSConfig.wpsState );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.isAPLocked  = %d", x_config.apWPSConfig.isAPLocked );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.deviceName  = %s", x_config.apWPSConfig.deviceName );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.apPin  = %s", x_config.apWPSConfig.apPin );
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.apPinLength  = %d", x_config.apWPSConfig.apPinLength);

    for(var=0;var<16;var++)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure x_config.apWPSConfig.UUID[%d] = 0x%X", var,x_config.apWPSConfig.UUID[var]);
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," OSW_WifiApConfigure wifiInterfaceName  = %s",wifiInterfaceName);

    errCode = xwifi_ap_configure(wifiInterfaceName, x_config);
    if(errCode <0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_configure, errno %d (%s) ",errCode, strerror(errno));
        fapConfigure = FALSE;
        return OSW_NOT_OK;

    }
    fapConfigure = TRUE;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"AP Configure is a success errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApGetNumberOfAssociatedDevices (OSWIfName  wifiInterfaceName,ULONG *numDevices)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
    uint32_t num_Wifi_Devices;
    int errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }
        /*Check for  XWIFI_OPERATING_MODE_MASTER and if ap_configure has been called or not*/
        if( gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if(FALSE == fapConfigure)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Access Point is not configured.Hence exiting fromt the function");
                errCode = OSW_NOT_OK;
                break;
            }
            else
            {
                errCode=xwifi_ap_get_num_associated_devices(wifiInterfaceName, &num_Wifi_Devices);
                if(errCode<0)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_get_num_associated_devices  errno %d (%s)",errno,strerror(errno));
                    break;
                }
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }
        *numDevices = num_Wifi_Devices;
        totalnumDevices = *numDevices;

    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"number of devices associated is %d errCode: %d", totalnumDevices,errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApGetAssociatedDeviceAddr (OSWIfName  wifiInterfaceName, ULONG deviceIndex, OSW_PNP_WIFI_MAC_ADDRESS *addr)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
    int i=0;
    int errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    do
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }
        if(NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }
        /*Check for  XWIFI_OPERATING_MODE_MASTER and if ap_configure has been called or not*/
        if( gWifi.supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if(FALSE == fapConfigure)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Access Point is not configured.Hence exiting fromt the function");
                errCode = OSW_NOT_OK;
                break;
            }

            for(i=0;i<totalnumDevices;i++)
            {
                if(i==deviceIndex)
                {
                    errCode = xwifi_ap_get_associated_device_addr(wifiInterfaceName,deviceIndex,&x_addr);
                    break;
                }
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }

        if(errCode<0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_get_num_associated_devices  errno %d (%s)",errno,strerror(errno));
            break;
        }

        memcpy((char *)addr,(char *)&x_addr,MAX_WIFI_MAC_ADDRESS_LENGTH);
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApConfigureAccessControlList (OSWIfName   wifiInterfaceName, UBYTE enable, OSW_PNP_WIFI_AP_ACL  *accessControlList)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT

    uint8_t flag =1;
    int errCode = OSW_OK;
    int numEntries =0;
    XWifiAPACL tmpAccessControlList;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }
        numEntries=accessControlList->numEntriesInList;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Associated device address %x %x %x %x %x %x",x_addr[0],x_addr[1],x_addr[2],x_addr[3],x_addr[4],x_addr[5]);
        tmpAccessControlList.aclListType =  accessControlList->aclListType;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"access control list type %x",tmpAccessControlList.aclListType);
        /*tmpAccessControlList.numEntriesInList = accessControlList->numEntriesInList;
        printf("\nnumber of entries is %d\n",tmpAccessControlList.numEntriesInList);*/
        tmpAccessControlList.numEntriesInList =0;
        tmpAccessControlList.list=NULL;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifiinterface name is %s ",wifiInterfaceName);

    /*   for(i=0;i<1;i++)
        {
            for(j=0;j<6;j++)
            {
                printf("\nlist contains %x\n",accessControlList->list[i][j]);
            }
        }
        for(i=0;i<1;i++)
        {
            memcpy(tmpAccessControlList.list[i], accessControlList->list[i],sizeof(XWifiMacAddress));
        }
         for(i=0;i<1;i++)
        {
            for(j=0;j<6;j++)
            {
                printf("\nlist contains %x\n",tmpAccessControlList.list[i][j]);
            }
        }*/
        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }

        if( gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if( gWifi.features & OSW_USB_WIFI_FEATURE_ACL)
            {
                if(0 == enable)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabling the Access Control List");
                    if(tmpAccessControlList.aclListType == OSW_USB_WIFI_AP_ACL_TYPE_BLACK_LIST )
                    {
                        errCode = xwifi_ap_configure_access_control_list(wifiInterfaceName, 0,NULL);
                        if(errCode<0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"error while configuring");
                            break;
                        }
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully configured access control list");
                    }
                    else
                    {
                        errCode = OSW_OK;
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Configuring Access Control List not required");
                        break;
                    }
                    /*
                    else if(tmpAccessControlList.aclListType == OSW_PNP_USB_WIFI_AP_ACL_TYPE_WHITE_LIST)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Configuring Access Control List not required");
                        errCode = xwifi_ap_configure_access_control_list(wifiInterfaceName, enable,&tmpAccessControlList);
                        if(errCode <0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_configure_access_control_list");
                        }

                    }*/
                }
                else
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling ap_configure_access_control_list ");
                    errCode = xwifi_ap_configure_access_control_list(wifiInterfaceName, flag,&tmpAccessControlList);
                    if(errCode <0)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed in xwifi_ap_configure_access_control_list error no is %d error is %s",errno,strerror(errno));
                        break;
                    }
                    else
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully configured access control list");
                    }
                }
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE ACL not supported");
                errCode = OSW_NOT_OK;
                break;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }
    }while(FALSE);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApGetumberOfDeniedSta ( OSWIfName wifiInterfaceName, ULONG *numDeniedSTA)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
    uint32_t noDeniedSta;
    int errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }
        /*Chech if working mode MASTER mode and  DENIED FEATURE LIST is defined  here*/
        if( gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if( gWifi.wifi_dev_info[wifi_dev_idx].features & OSW_USB_WIFI_FEATURE_DENIED_LIST)
            {
                errCode=xwifi_ap_get_num_associated_devices(wifiInterfaceName, &noDeniedSta);
                if(errCode<0)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_get_num_associated_devices  errno %d (%s)",errno,strerror(errno));
                    break;
                }
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE DENIED LIST NOT SUPPORTED");
                errCode = OSW_NOT_OK;
                break;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }
        *numDeniedSTA=noDeniedSta;
        totalDeniedDevices= *numDeniedSTA;
    }while(FALSE);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApRetrieveDeniedStaList ( OSWIfName  wifiInterfaceName, ULONG deniedSTAIndex,  OSW_PNP_WIFI_MAC_ADDRESS * deniedAddress)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT

    int i=0;
    int errCode = OSW_OK;
    XWifiMacAddress x_deniedAddress;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }
        /*Chech if working mode MASTER mode and  DENIED FEATURE LIST is defined  here*/
        if( gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if( gWifi.features & OSW_USB_WIFI_FEATURE_DENIED_LIST)
            {
                for(i=0;i<totalnumDevices;i++)
                {
                    if(i==deniedSTAIndex)
                    {
                        errCode =xwifi_ap_retrieve_denied_sta_list(wifiInterfaceName,deniedSTAIndex,&x_deniedAddress);
                        break;
                    }
                }
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"WIFI FEATURE DENIED LIST NOT SUPPORTED");
                errCode = OSW_NOT_OK;
                break;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }
        if(errCode<0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_get_num_associated_devices  errno %d (%s)",errno,strerror(errno));
            break;
        }

        memset(deniedAddress,0,sizeof(OSW_PNP_WIFI_MAC_ADDRESS));
        memcpy(deniedAddress,x_deniedAddress,sizeof(OSW_PNP_WIFI_MAC_ADDRESS));

    }while(FALSE);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

OSW_STATUS OSW_WifiApResetDeniedStaList ( OSWIfName   wifiInterfaceName)
{
#ifdef SHIM_CONFIG_WIFI_AP_SUPPORT
    int errCode = OSW_OK;
    UBYTE wifi_dev_idx = INVALID_WIFI_DEVICE_INDEX;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {
        if(gWifi.fd < 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"wifi device not opened");
            errCode = OSW_NOT_OK;
            break;
        }

        if (NULL == wifiInterfaceName)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Wifi Interface Name");
            errCode = OSW_PARAMETER_ERROR;
            break;
        }

        wifi_dev_idx = SHIM_GetWfiDevIndexByDevName(wifiInterfaceName);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_idx = %d", wifi_dev_idx);

        if(INVALID_WIFI_DEVICE_INDEX == wifi_dev_idx)
        {
            errCode = OSW_NOT_OK;
            break;
        }

        if( gWifi.wifi_dev_info[wifi_dev_idx].supportingOperatingModes & OSW_USB_WIFI_OPERATING_MODE_MASTER)
        {
            if( gWifi.wifi_dev_info[wifi_dev_idx].features & OSW_USB_WIFI_FEATURE_DENIED_LIST)
            {
                errCode = xwifi_ap_reset_denied_sta_list(wifiInterfaceName);
                if(errCode<0)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in xwifi_ap_reset_denied_sta_list");
                    break;
                }
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"WIFI FEATURE DENIED LIST NOT SUPPORTED ");
                errCode = OSW_NOT_OK;
                break;
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed in Operating mode is not in MASTER MODE");
            errCode = OSW_NOT_OK;
            break;
        }
    }while(FALSE);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," errCode: %d", errCode);
    return errCode;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
    return OSW_NOT_OK;
#endif /* (SHIM_CONFIG_WIFI_AP_SUPPORT) */
}

#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) && defined(SHIM_CONFIG_WIFI_SUPPORT)
/******************************************************************************
 * Function     :  SHIM_WiFi_OpenFifo
 * Description :  This API setup the WiFi Fifo
 * Inputs        :  Filename, read_fd, and write_fd
 * Ouputs       :  HDI Status
 * Returns      :  0 on Success  -1 on Failure
 ******************************************************************************/
static int  SHIM_WiFi_OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int iRValue=-1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "WiFi OpenFifo filename = %s", filename);

      iRValue    = mkfifo((char *)filename, S_IRWXU);
    *read_fd  = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open((char*)filename, O_WRONLY);

    unlink((char*)filename);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT, "Status:%d",iRValue);

    return iRValue;
}

/******************************************************************************
 * Function     :  SHIM_WiFi_ReadFifo
 * Description :  This API Read the WiFi Information
 * Inputs        :  WiFi FiFo buffer to read the info
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_WiFi_ReadFifo ( char acWiFi_Fifo_buf[ ] )
{
    HDI_STATUS HDIStatus=OSW_NOT_OK;
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int                iRetVal = -1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = read (f_WiFiFifoReadFd, acWiFi_Fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

    if (iRetVal > 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes read, Data: < %s >", iRetVal, acWiFi_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
#endif /* SHIM_CONFIG_WIFI_AP_SUPPORT */

    return HDIStatus;
}

/******************************************************************************
 * Function     :  SHIM_WiFi_WriteFifo
 * Description :  This API Write the WiFi Information
 * Inputs        :  WiFi FiFo buffer to write the FiFo
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_WiFi_WriteFifo (char acWiFi_Fifo_buf[])
{
    HDI_STATUS HDIStatus=OSW_NOT_OK;
#ifdef SHIM_CONFIG_WIFI_SUPPORT
    int                iRetVal = -1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = write (f_WiFiFifoWriteFd, acWiFi_Fifo_buf, strlen(acWiFi_Fifo_buf));

    if (iRetVal > 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes written, Data: < %s >", iRetVal, acWiFi_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE Not Supported");
#endif /* SHIM_CONFIG_WIFI_AP_SUPPORT */

    return HDIStatus;
}
#endif /*defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT && SHIM_CONFIG_WIFI_SUPPORT)*/


