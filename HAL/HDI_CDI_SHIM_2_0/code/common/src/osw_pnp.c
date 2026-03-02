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
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name                  :  osw_pnp.c
*  Author                      :
*  Originated                 :  1/July/2009
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Medapati Arun    $$Date:   Jul 1 2009 14:14:00  $
*  $Revision:   1.0  $$Author:   Sridhar Gaddam $$Date:   Jul 15 2009 14:14:00  $*
******************************************************************************/
/*
CQ=>ULive00751789:PNP Refactoring and  eSATA interface support--v1.49
CQ=>ULive00770278:compilation error in SHIM when USB network feature is enabled for a project--v1.52
CQ=>ULive00778031:PNP notification to CORE called multiple times from SHIM for Unsupported PNP device--v1.56
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00796487:Changing the HOTPLUG helper priority from 0 to 14 --v1.70
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00900161-Disable green list requirements of USB MSD with project configurable parameter v 1.94
CQ=>ULive00969151-Posting invalid data from PNP interface for eSATA during cold-plug v2.03
CQ=>ULive0100542 - Shim enhancement to set the preferred and number of storage devices to be notified to core v2.20
CQ=>ULive00889950-USB-WiFi interface support in SHIM 2.0 -v2.42
CQ=>ULive01136791-shim is not posting USB MSD hot plug event  to higher layers in particular scenario v2.45
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM -v2.48,2.49
CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52
CQ=>ULive01254057 - USB HDD detection is taking more time [20sec in huawei with same HDD 55 sec in 7111] than compared to Huawei - v2.60
CQ=>ULive01257209 - Issue fixed for hotunplug and hotplug of the mic device for Karaoke 2.62
CQ=>ULive01152866- [Wi-fi][Evol aura]STB  supports  multiple Wi-Fi devices connected to the STB v2.64
CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68
CQ=>ULive01266382 => Wifi FD related  changes to be brought on main 2.71
CQ=>ULive01268110 - Crash observed on Record LED status update v2.74
CQ=>ULive01272516 - Issue in plug in and plug out of the sound input dev (mic) 2.80
CQ=>ULive01274378 Changes in parameter name due to header file modification for Panorama v2.81
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
Changes for Wifi, Used CQ=>ULive01281952 - SHIM2.0 makefile changes needed to support STBS and Karaoke - v2.91
CQ=>ULive01282446 - NDS:No networks are detected and listed on connecting 2 dongles to the STB -v2.95
CQ=>ULive01289663: [WiFI] Wifi gets disabled and doesn't reconnect to the last connected nw on plug out/in - v2.99_CI_227
CQ=> ULive01291867 - USB related changes to report the statistics to Panorama agent CI_231
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.13_CI_242
CQ=>ULive01300996 - Unplug not posted to CORE for USB DTT  tuner v3.14_CI_244
CQ=>ULive01296686 - Updation of the global variable gWifiDevice.SCAN on plug-in plug-out
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254,CI_258
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01482996 - [Clone 1482080]-Blank screen seen when performed progressive playback of DTT-TBR content after removing dongle - CI_289
CQ=>ULive01471113:Removing dependency between USB helper and SATA MSD in SHIM code CI_313
CQ=>ULive01721808-interface for internal storage partition support CI_349, CI_351, CI_353 ,CI_358
Using this CQ=>ULive01739425 for warning removal
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01910901 ->Changes to call xstore_initialise() when when wifi and ext2 features are enabled.  -CI_399
CQ=>ULive01918827-After reading INTERNAL_WIFI from device.cfg, usb_devtype has to be updated with OSW_USB_DEV_TYPE_WIFI for OSW_BUS_TYPE_USB CI_405
CQ=>ULive01917302- Using this CQ to provide a fix for wifi support CI_411
CQ=>ULive01921547 - To update wifi-fd for internal wifi with hotplug support enabled. CI_413
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427 (unplugged event handled for usb modem)
CQ=> ULive02059516  - Provide the unique device number while inserting the external devices CI_452
CQ=>ULive02066447 - [TataSky HDPVR][HDR5] Pitch calculation is not done and karaoke score is not generated/Mike is not detected immediately - CI_453
CQ=>ULive02079111 - changes to support for PCM_SAMPLE_RATE of 44.1kHz CI_462
CQ=>ULive01954559 - Adding a macro for the changes to support Sample Rate 44_1kHz for the PCM Player during run time CI_465
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02217763 -Initializing the device number to avoid  infinite loop on boot up CI_488
CQ=>ULive02230421  - Genie Tool Support: For USB Device CI_499
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_507
CQ=>ULive02317619 - Support for vodafone dongle in SHIM - CI_524
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
CQ=>ULive02385910 : Box crashes on going to standby when GSM/CDMA dongle is connected CI_577
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
CQ=>ULive02394382: HID device class Handling in SHIM
CQ=>ULive02396385:Coldplug/Hotplug HID device handling in SHIM
CDETS=>CSCyg90055:[7252] STB auto reboots after booting up to AV when the CDMA USB dongle is connected and booted up
CQ=> ULive02402985-Changes required to report additional params and fix for param values to be checked in

*/

#ifdef STBS
#include <stdio.h>              /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif
#include <stdbool.h>
#include "osw_iface.h"
#include "osw_pnp.h"

#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
#include "ucos.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "nds/xhotplug.h"
#include "nds/xusb.h"
#include "nds/xstd.h"
#include "nds/xstore.h"
#include "nds/xnet.h"
#include <time.h>
#ifdef SHIM_USB_TUNER_SUPPORT
#include "nds/xusbtuner.h"
#include "tuner.h"
#include "shim_fe_inc.h"
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#include "shim_terrestrial_fe_inc.h"
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
#include "type.h"
#endif /* SHIM_USB_TUNER_SUPPORT */
#include "common.h"

#if defined(SHIM_USB_MODEM_SUPPORT)
#include "shim_modem.h"
#include "osw_serial.h"
#include "nds/xserial.h"
#endif /* SHIM_USB_MODEM_SUPPORT */

/*to be removed once the helpers give the baseline which includes xpcm.h in FOS_INC*/
#ifdef SHIM_PCM_HELPER_SUPPORT
#include "shim_pcmplayer.h"
#include "nds/xpcm.h"
#endif /*SHIM_PCM_HELPER_SUPPORT*/

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
#include "shim_panorama.h"
#endif /*SHIM_CONFIG_PANORAMA_SUPPORT*/

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined (SHIM_CONFIG_WIFI_SUPPORT)
#include "osw_wifi.h"
#include "nds/xwifi.h"

#ifndef SHIM_CONFIG_USB_WIFI_INTERFACE_NAME
#define SHIM_CONFIG_USB_WIFI_INTERFACE_NAME "ce00"
#endif /* SHIM_CONFIG_USB_WIFI_INTERFACE_NAME */
#endif  /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(USB_SHIM)
XDEBUG_DEFINE_FILE("osw_pnp.c", USB_SHIM)
static const char *shim_ver = "USB_SHIM 2.0";
SHIM_XDebugLog(usb, USB_SHIM)
#endif



#define SECTOR_SIZE                 512         /* Size of a sector */
#define DEFAULT_BUF_SIZE    SECTOR_SIZE         /* Default size of the size. Set to size of the sector */

#ifndef USB_STORAGE_EVENT_TIMEOUT
#define USB_STORAGE_EVENT_TIMEOUT   (30*1000)  /* Time in which PNP event will be posted to core if storage event
                                               is not received from the helpers. Set to 30 seconds */
#endif

#define POLL_INDEFINITE_TIMEOUT (-1)        /* Indefinite poll time. This is used for setting the poll to wait till an event is received */
#define USB_MSD_DEVICE_CLASS 8              /* Class Id of the USB Mass Storage Device */
#define USB_HID_DEVICE_CLASS  (3)
#define USB_WMS_DEVICE_CLASS (0xEF)            /* Class Id of the USB wireless miscellaneous Device */
#define USB_SOUND_DEVICE_CLASS 1            /*Class Id for USB PCM Device*/
#define USB_VENDOR_SPECIFIC_CLASS (0xFF)        /* Class Id of the USB Network Device */
#define USB_COMMUNICATION_DEVICE_CLASS (0x02)    /* Class Id of the USB Communication Device Class. Device class for new Vodafone USB ethernet
                                                    dongle is not vendor specific, so adding communication device class. Currently
                                                    USB_COMMUNICATION_DEVICE_CLASS and USB_VENDOR_SPECIFIC_CLASS is treated the same */
#define USB_WIRELESS_CONTROLLER_CLASS (0xE0)        /* Class Id of the USB Bluetooth Device */

/* Note: USB_WMS_DEVICE_CLASS & USB_CAM_DEVICE_CLASS have same value (0xEF). Exercise caution in switch case  */
#define USB_CAM_DEVICE_CLASS (0xEF)            /* Class Id of the USB CAM Device */

#define SYSFS_PATH_LENGTH 30                /* Length of SysFs path */


#if   defined(TERRESTRIAL_FRONTEND_SUPPORTED) && defined(SHIM_USB_TUNER_SUPPORT)
extern SHIM_TERRESTRIAL_FE_STATUS gTERRFE[];
#endif /*defined(TERRESTRIAL_FRONTEND_SUPPORTED) && defined(SHIM_USB_TUNER_SUPPORT)*/

#ifdef MAX_NUMBER_OF_PNPDEVICES
#define MAX_USB_DEVICES_SUPPORTED MAX_NUMBER_OF_PNPDEVICES
#else
#define MAX_USB_DEVICES_SUPPORTED 3
#endif /* MAX_NUMBER_OF_PNPDEVICES */

#define MIN(_a_,_b_)  (((_a_)<(_b_))?(_a_):(_b_))
#define TERMINATOR_STRING_LENGTH_FOR_VERNDOR_NAME (2)
#define USB_CONFIG_FILE_NAME    "/NDS/config/usb.cfg" /* usb.cfg file for configuring vendor id, product id and other fields of USB device */
#define  MAX_PNP_DEVICE_CONFIG                     (8) /* maximum configurations */
#define  MAX_USB_MODEM_DEVICE_CONFIG        (6) /* maximum usb modem device configurations */

#define  PNP_DEVICE_CONFIG_FILE_LINE_LEN  (100)  /* for each line length of usb.cfg file */
#define  PNP_DEVICE_CONFIG_MAX_TOKEN_STR_LEN   (32) /* string length for configuration */
#define  PNP_DEVICE_CONFIG_MAX_TOKEN_SIZE            (2) /* bus Types: USB and SATA */
#define  PNP_DEVICE_CONFIG_INVALID_TOKEN            (0xFF) /* bus Types: USB and SATA */


#define    USB_LANGUAGE_ENGLISH_UK         0x0809
#define    USB_LANGUAGE_ENGLISH_USA    0x0409


#define XHOTPLUG_DEVICE_TYPE_SOUND (0x00001000)     /*Temporary addition here.Will be a part of Hotplug Helper*/
#define USB_PCM_HELPER_CLIENT_PRIORITY 40           /*Task Priority yet to be decided by the Architect*/
#define MAX_NUM_MIC_DEVICES 1           /*maximum no of PCM devices*/
/* FOR KARAOKE */
#define SHIM_USB_DEVICE_PLUGGED 1 /*To indicate device is plugged*/
#define SHIM_USB_DEVICE_UNPLUGGED 0 /*To indicate device is unplugged*/



#define OSW_PNP_HOT_PLUG_FDS        1

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
 #define OSW_PNP_WIFI_FDS           1
#else
 #define OSW_PNP_WIFI_FDS           0
#endif /* SHIM_CONFIG_WIFI_SUPPORT */

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
 #define OSW_PNP_POWER_STATE_FDS        1
#else
 #define OSW_PNP_POWER_STATE_FDS        0
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */



#define OSW_PNP_MAX_FDS_TO_POLL     OSW_PNP_WIFI_FDS + OSW_PNP_POWER_STATE_FDS + OSW_PNP_HOT_PLUG_FDS

extern BOOLEAN IsBoxWakupFromPstandbySuspend;
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
 extern OS_EVENT *power_sem;
static int  SHIM_OSW_PNP_OpenFifo( char *filename,int *read_fd, int *write_fd);
static HDI_STATUS SHIM_OSW_PNP_ReadFifo ( char acPNP_Fifo_buf[ ] );
static HDI_STATUS SHIM_OSW_PNP_WriteFifo (char acPNP_Fifo_buf[]);
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)

#if defined(SHIM_WIFI_DONGLE_POWER_DOWN_DEFINED)
OSW_STATUS retstatus;
#endif /*SHIM_WIFI_DONGLE_POWER_DOWN_DEFINED */

UBYTE gNotifiedWifiDevicesCount = 0;    /*number of wifi devices notified to core*/
OSW_PNP_WIFI_INFO    gWifi;     /* internal structure for wifi device which is used for validating interface APIs */
extern int SHIM_OpenWiFiDevice(void);
extern void OSW_wifi_main(void);
extern OSW_STATUS SHIMFormCoreUsbWifiEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);

UBYTE SHIM_GetSlotToUpdateWifiDevInfo(UBYTE device_number);
void SHIM_InitWifiDevNum(UBYTE dev_no, BOOLEAN init_with_inc_idx);
void SHIM_InitialiseWifiDevInfo(void);
UBYTE SHIM_GetWfiDevIndexByDevName(XWifiIfName wifi_dev_name);

#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
static OSW_STATUS SHIMgetVendorAndManufacturer(char *deviceName, char *vendor_name, int length);
static OSW_STATUS FormCoreUSBMSDEvent( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev, DeviceName deviceName);
#endif

#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
static OSW_STATUS FormCoreUSBNetworkEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);
#endif

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
static SHIM_DEV_INFO* SHIMgetBluetoothDeviceFromList(OSW_USB_DEV_TYPE devType);
static OSW_STATUS FormCoreUSBBluetoothEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);
#endif

HDI_STATUS OSW_pnp_init(void );
void OSW_pnp_close( void);
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
static void OSW_pnp_main(void *data);
#endif
#ifdef SHIM_HID_DEVICE_SUPPORT
static OSW_STATUS FormCoreUSBHIDEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);
SHIM_DEV_INFO* SHIMgetHIDDeviceFromList(char *deviceName);
int gNotifiedHIDDevicesCount =0;/*the varibale maintains the count of HID devices ACTIVE and notified to CORE*/
#endif

UBYTE getDeviceNumber(void);
#ifdef SHIM_USB_HOTPLUG_SUPPORT
static OSW_STATUS FormCoreUSBEvent( const XUSBDeviceInfo*, OSW_PNP_DEV_INFO*);
#endif
static OSW_STATUS handle_cold_plugged_devices(void);

#if defined(SHIM_ESATA_SUPPORT) || defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
OSW_STATUS FormCoreSATAEvent_fromXStore( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev);
extern OSW_STATUS OSW_StorePartitionInit(void);

static int ata_identify_format_string(char*, int);
#endif

//USB - TUNER
#ifdef SHIM_USB_TUNER_SUPPORT
#define NOTIFY_FD_BUFFER_SIZE   25
extern int gtunerWriteFifoFd; /* Write fd of the FIFO for notifying the Hybrid task */
char fifobuffer[NOTIFY_FD_BUFFER_SIZE]={0};

#endif /* SHIM_USB_TUNER_SUPPORT */
extern unsigned long gTotalTuners;

extern bool isgenie;
struct pollfd gpollfds[OSW_PNP_MAX_FDS_TO_POLL];


uint32_t SHIM_ConvertUSBTunerModes ( uint32_t usbtunermodes );
extern int SHIM_GetTypeMapSlotBydevname ( char *devicename );
extern int SHIM_GetFDByMapSlot ( int slot );
extern int  SHIM_GetFreeTunermapSlot ( char *devicename );
extern HDI_STATUS SHIM_FreeTunerMapBySlot ( int slot );
extern int  SHIM_GetFreeTerrFESlot ( char *devicename );
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
extern int SHIM_GetTerrFESlotBydevname ( char *devicename );
extern HDI_STATUS SHIM_FreeTerrFEBySlot ( int slot );
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
extern BOOLEAN SHIM_MapTunerInfo ( int frontEndFD, uint32_t modes,int device_no,
                                                        int  typemapslot,char *devname,BOOLEAN bIsUSBType );

//USB - TUNER

#ifdef SHIM_USB_TUNER_SUPPORT
extern HDI_STATUS SHIMDemuxUnrouteXt(DEVICE_NO demux_device,XCONNECTION xconnection);
extern HDI_STATUS SHIMDeactivateRfFrontEndXt(XCONNECTION xconnection,
                                                                                      RF_FRONT_ENDS front_end,
                                                                                      DEVICE_NO device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern int SHIM_GetTunerIndex(SHORT tun_idx, RF_FRONT_ENDS fe_type);
#endif

#endif /* SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_ESATA_SUPPORT
static int ata_identify_format_string(char*, int);
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
extern bool isgenie_PNP_CONNECT;
HDI_STATUS SHIM_OSW_PNP_Trigger_USBPendingEvents(Void);
#endif

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)
extern int32_t xusb_query_device(const DeviceName * const storageDevice, XUSBDeviceInfo * const usbDeviceInfo );
#endif

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
int value_ptr_pnp;
#endif
static int f_PNPFifoReadFd  = -1;
static int f_PNPFifoWriteFd  = -1;
extern HDI_STATUS SHIM_WiFi_WriteFifo (char acWiFi_Fifo_buf[]);
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/



#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
extern BOOLEAN SHIMisDeviceMasked(ULONG vendorId, ULONG productId, UBYTE *serialNumber);
extern MASK_DEVICE_DETAILS gMaskDevice;/* Details of the device that needs to be masked */

#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
int UsbMsdWriteFifoFd=-1, UsbMsdReadFifoFd=-1;  /* Fifo used for waking up the task when core requests for
                                                                                           throughput of the connected device*/
#else
extern int SHIMGetMaskDeviceConfiguration(void);
#endif  /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_CONFIG_RS232_SUPPORTED)
extern XSerialDeviceInfo tmpDeviceInfo; /* common variable for receiving serial device information */
#endif

#if defined(SHIM_USB_MODEM_SUPPORT)
#define XUSB_ERROR_TRANSFER_NO_DEVICE   -4 /* The value -4 means LIBUSB_ERROR_NO_DEVICE */
SERIAL_DEVICE_CONFIG_INFO gSerialDeviceConfig;/* Details of the device that needs to be masked */

static OSW_USB_DEVICE_CONFIG_INFO usb_modem_config[MAX_USB_MODEM_DEVICE_CONFIG]; /* usb modem configuration from usb.cfg file for device validation */
static void SwitchMSDtoModem(OSW_USB_DEV_INFO usb, DeviceName     device);
static BOOLEAN SHIM_hotPlugSerialDevice(XHotplugEvent hotplug_event, char *deviceName, XSerialDeviceInfo *pSerialDeviceInfo);
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
static USHORT SHIM_getifaceFromDeviceName(char *deviceName);
static BOOLEAN IsUSBDevicePresentInDeviceList(char *deviceName);
#endif
void SHIMUpdateUsbModemDeviceConfig(USHORT dev_index, OSW_USB_DEVICE_CONFIG_INFO usbModemConfig);
#endif /* SHIM_USB_MODEM_SUPPORT */

int  SHIM_GetNoOfUSBDevicePerType( OSW_USB_DEV_TYPE usbdevtype);

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
static int num_of_hdd=0;
static int num_of_usb_dev=3;
#endif
static int timeout = POLL_INDEFINITE_TIMEOUT;   /* time out that will be used in poll for pnp devices.
                                                By default set to indefinite */

#ifdef SHIM_CONFIG_PREFERRED_STORAGE_DEVICE
STORAGE_DEVICE_PREFERENCE gPreferredStorageDevice = NO_PREFERRED_DEVICE; /* default there is no preferred device */
#endif

#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
UBYTE gMaxStorageDevices  = 0xff;    /*number of storage devices  to be notified*/
#endif


/* This structure is the node of the linked list used for storing the devices connected to the STB */
typedef struct shim_device_s
{
    char *pDeviceName;            /* Device Name of the device connected to STB */
    SHIM_DEV_INFO *devInfo;        /* Complete device information */
    struct shim_device_s *next;    /* Next pointer of the linked list */
}shim_devices_t;

#define MAX_DEV_COUNT   100

static UBYTE f_DeviceNumberTpl[MAX_DEV_COUNT];
static UBYTE f_FreeDevIndex;

/* For PCM SUPPORT */
#ifdef SHIM_PCM_HELPER_SUPPORT
extern bool dev_started;
XPCM_VTable_v2 gPcmVtableV2;/*PCM helper device virtual table*/

xpcm_handle_t *pcmHandler=NULL;

int32_t gPcmHelperDevCaptureHandle = -1; /* added by numans. This variable will be the handle of opened pcm helper capture device */
xpcm_handle_t gPcmHandler[MAX_NUM_MIC_DEVICES];/*global handler to identify the PCM helper device*/
SHIM_PCM_DATA shimPcmData[MAX_NUM_MIC_DEVICES];
int32_t gMicDev_no = 0;

extern bool g_is_44_1_suported;


extern int SHIM_Handle_PcmDataProcessing(xpcm_handle_t gPcmHandler, XPCM_Data *pcmData);
static OSW_STATUS HDISHIMPcmInitialise(void);
static OSW_STATUS SHIMPcmDeviceOpen(UBYTE dev_no);
extern int SHIMPcmDeviceConfigureParams(XPCM_DeviceInfo *tempPcmDevInfo,XPCM_DeviceConfig *pcmDeviceConfig);
SHIM_DEV_INFO* SHIMgetAudioDeviceFromList(char *deviceName);
static OSW_STATUS FormCoreUSBAudioEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev);
static OSW_STATUS SHIMBindPcmDevice(XUSBDeviceInfo usbDevInfom, SHIM_DEV_INFO *pShim_dev_info,OSW_PNP_DEV_INFO *pnp_dev_info);
extern HDI_STATUS HDISHIM_EnablePCMMixing(DEVICE_NO dev_no,BOOLEAN enable);
#endif
#ifdef SHIM_USB_TUNER_SUPPORT
OSW_STATUS OSW_USBTunerConfig (  SHIM_DEV_INFO *pShim_dev_info );
HDI_STATUS   SHIM_HandleUSBTunerPlug ( XHotplugEvent *photplug_event );
HDI_STATUS  SHIM_HandleUsbTunerUnplug( XHotplugEvent *photplug_event );
#endif/*SHIM_USB_TUNER_SUPPORT*/
 /* end of PCM SUPPORT */
/*end of KARAOKE*/


/* List to store all the information about the PNP devices connected to the STB */
shim_devices_t *deviceInfoList = NULL;
UBYTE gNotifiedStorageDevicesCount = 0;    /*number of storage devices notified to core*/
uint32_t gtotalPnpDevicesForEvents = 0; /* Number of devices for polling the helper events */

SHIM_DEV_INFO* SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE devType);

OSW_STATUS SHIMaddDeviceToList(char*, SHIM_DEV_INFO*);
static OSW_STATUS SHIMremoveDeviceFromList(char*);
void freeShimDevInfo(SHIM_DEV_INFO*);
static int SHIMgetUnPostedDeviceCount(void);
SHIM_DEV_INFO* SHIMgetUnPostedDeviceInfo(void);
SHIM_DEV_INFO* SHIMgetDeviceFromList(char*);
SHIM_DEV_INFO* SHIMgetDeviceFromList_byDeviceNo(int);
BOOLEAN SHIMupdateDeviceToList(char *deviceName, SHIM_DEV_INFO *pDevInfo);

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT) ||  defined(SHIM_USBCAM_DEVICE_SUPPORT)
/* This structure is to parse the usb.cfg file configurations */
typedef struct
{
    char        token_str[PNP_DEVICE_CONFIG_MAX_TOKEN_STR_LEN]; /* Token string */
    OSW_BUS_TYPE busType; /* value of token string */
}PNP_DEVICE_TOKEN_INFO;

static PNP_DEVICE_TOKEN_INFO gusbDeviceToken[PNP_DEVICE_CONFIG_MAX_TOKEN_SIZE] = /* Token information to parse the usb.cfg file */
                                                    {
                                                        {"USB_DEVICE_CONFIG", OSW_BUS_TYPE_USB},
                                                        {"SATA_DEVICE_CONFIG", OSW_BUS_TYPE_SATA}
                                                    };
static OSW_USB_DEVICE_CONFIG_INFO gusbConfig[MAX_PNP_DEVICE_CONFIG]; /* store all configurations from usb.cfg file */
static USHORT gmaxPnpDevices = 0;

void SHIM_CheckUsbDeviceToken (const char *str, USHORT *token);
static void GetUsbDeviceConfig(char* str, OSW_USB_DEVICE_CONFIG_INFO *usbDeviceConfigInfo);
static int SHIMGetUsbDeviceConfig(void);

void SHIMUpdateUsbDeviceConfig(USHORT dev_index, OSW_USB_DEVICE_CONFIG_INFO usbConfig);
void SHIMUpdateMaxPnpDevices(USHORT numOfDevices);
void SHIMResetUsbConfig(void);
extern BOOLEAN isDeviceCfgRead;
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT  || SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
uint32_t get_SMARTAttribute(uint8_t ui8AttributeID,XStoreSMARTAttribute  *attributeInfo);
HDI_STATUS SHIMGetHddPowerState(uint32_t *pow_State,int instance,char *dev_name);
#endif
extern SHIM_DEVICE_CFG gstDeviceCfg;
extern BOOLEAN isDeviceCfgRead;

#ifdef SHIM_CONFIG_WIFI_SUPPORT
HDI_STATUS OSW_pnp_wifi_init(void);
HDI_STATUS OSW_wifi_notify(void);
#endif

extern OS_EVENT *partition_sem ;



#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
/******************************************************************************
 * Function:      OpenFifo()
 * Inputs:         filename, readfd, writefd.
 * Ouputs:        poll_timer
 * Returns:
 * Description:
 ******************************************************************************/
static int OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int  rv=-1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
#ifndef STBS_PLATFORM
    rv = mkfifo((char *)filename, S_IRWXU);
#else
    rv = mkfifo((char *)filename, 0700);
#endif

    if(rv<0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"filename:%s, return:%d errno = %d", filename, rv,errno);
        return (rv);
    }

    *read_fd = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open((char*)filename, O_WRONLY);
    unlink((char*)filename); /* if failure is due to existing fifo */
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",rv);
    return (rv);
}
#endif  /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */

#ifdef SHIM_CONFIG_WIFI_SUPPORT
HDI_STATUS OSW_wifi_notify(void)
{

    OSW_PNP_DEV_INFO pnp_dev_info = {0};
    OSWIfName wifiInterfaceName = {0};

    HDI_STATUS res = OK;
    int dev_count = 0;
    UBYTE dev_no = 101;
    BOOLEAN corenotify=false;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    SHIM_InitialiseWifiDevInfo();
    SHIM_InitWifiDevNum(dev_no, TRUE);

    if(isDeviceCfgRead!=FALSE)
    {
        for(dev_count=0;dev_count<gstDeviceCfg.NumOfDevices;dev_count++)
        {

            if(gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype==OSW_USB_DEV_TYPE_WIFI)
            {
                break;
            }

            pnp_dev_info.bus_type = gstDeviceCfg.pstDeviceConfig[dev_count].device.busType;

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PNP BUS TYPE IS %d", pnp_dev_info.bus_type);
            if((gstDeviceCfg.pstDeviceConfig[dev_count].device.devtype== DEVICE_CFG_TYPE_INTERNAL_WIFI) &&(pnp_dev_info.bus_type==OSW_BUS_TYPE_RGMII))
            {
                    pnp_dev_info.bus.rgmii_info.device_name = (char *)malloc(NDS_MAX_DEV_LENGTH);
                    pnp_dev_info.bus.rgmii_info.device_name_length=strlen(gstDeviceCfg.pstDeviceConfig[dev_count].deviceName);
                    strcpy(pnp_dev_info.bus.rgmii_info.device_name,gstDeviceCfg.pstDeviceConfig[dev_count].deviceName);
                    pnp_dev_info.bus.rgmii_info.devtype=OSW_USB_DEV_TYPE_WIFI;

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE NAME IS %s",pnp_dev_info.bus.rgmii_info.device_name);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE NAME LENGTH is %d",pnp_dev_info.bus.rgmii_info.device_name_length);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE TYPE IS %d",pnp_dev_info.bus.rgmii_info.devtype);
                    corenotify = TRUE;
            }
            else if((gstDeviceCfg.pstDeviceConfig[dev_count].device.devtype== DEVICE_CFG_TYPE_INTERNAL_WIFI)&&(pnp_dev_info.bus_type==OSW_BUS_TYPE_USB))
            {
                pnp_dev_info.bus.usb.vendor_name=NULL;
                pnp_dev_info.bus.usb.vendor_name_length=0;
                pnp_dev_info.bus.usb.serial_number= NULL;
                pnp_dev_info.bus.usb.serial_number_length=0;
                pnp_dev_info.bus.usb.device_name = (char *)malloc(NDS_MAX_DEV_LENGTH);
                pnp_dev_info.bus.usb.device_name_length=strlen(gstDeviceCfg.pstDeviceConfig[dev_count].deviceName);
                strcpy(pnp_dev_info.bus.usb.device_name,gstDeviceCfg.pstDeviceConfig[dev_count].deviceName);
                pnp_dev_info.bus.usb.device_class  = gstDeviceCfg.pstDeviceConfig[dev_count].device.device_class;
                pnp_dev_info.bus.usb.usb_devtype   = OSW_USB_DEV_TYPE_WIFI;
                pnp_dev_info.bus.usb.product_id    = gstDeviceCfg.pstDeviceConfig[dev_count].device.product_id;
                pnp_dev_info.bus.usb.protocol      = gstDeviceCfg.pstDeviceConfig[dev_count].device.protocol;
                pnp_dev_info.bus.usb.sub_class     = gstDeviceCfg.pstDeviceConfig[dev_count].device.sub_class;
                pnp_dev_info.bus.usb.vendor_id     = gstDeviceCfg.pstDeviceConfig[dev_count].device.vendor_id;

                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," pnp_dev_info.bus.usb.usb_devtype is %d", pnp_dev_info.bus.usb.usb_devtype);
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"pnp_dev_info.bus.usb.product_id   is %d",pnp_dev_info.bus.usb.product_id  );
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE NAME IS %s",pnp_dev_info.bus.usb.device_name);
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE NAME LENGTH is %d",pnp_dev_info.bus.usb.device_name_length);
                corenotify = TRUE;
            }
            else
            {
                 USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Unknown bus type");
            }
            strncpy(gWifi.wifi_dev_info[dev_count].wifi_interface_name,gstDeviceCfg.pstDeviceConfig[dev_count].deviceName,MAX_INTERFACE_NAME_LEN);
            if(corenotify == TRUE)
            {
                res = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, gWifi.wifi_dev_info[dev_count].device_no, &pnp_dev_info);
                if(res != OSW_OK)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",res);
                    memset(gWifi.wifi_dev_info[dev_count].wifi_interface_name,0,MAX_INTERFACE_NAME_LEN);
                }
                else
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                }
            }
        }
    }
    else
    {
        pnp_dev_info.bus_type = OSW_BUS_TYPE_USB;
        //pnp_dev_info.bus.usb.device_class = USB_VENDOR_SPECIFIC_CLASS;
        pnp_dev_info.bus.usb.device_class = 0Xff;
        pnp_dev_info.bus.usb.usb_devtype = OSW_USB_DEV_TYPE_WIFI;
        pnp_dev_info.bus.usb.device_name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        strncpy(pnp_dev_info.bus.usb.device_name,SHIM_CONFIG_USB_WIFI_INTERFACE_NAME,strlen(SHIM_CONFIG_USB_WIFI_INTERFACE_NAME));
        strcpy(wifiInterfaceName, SHIM_CONFIG_USB_WIFI_INTERFACE_NAME);
        pnp_dev_info.bus.usb.vendor_name=NULL;
        pnp_dev_info.bus.usb.vendor_id=0;
        pnp_dev_info.bus.usb.vendor_name_length=0;
        pnp_dev_info.bus.usb.serial_number= NULL;
        pnp_dev_info.bus.usb.serial_number_length=0;
        pnp_dev_info.bus.usb.product_id=0;
        pnp_dev_info.bus.usb.protocol=0;
        pnp_dev_info.bus.usb.device_name_length=strlen(SHIM_CONFIG_USB_WIFI_INTERFACE_NAME);

        strcpy(gWifi.wifi_dev_info[dev_count].wifi_interface_name,SHIM_CONFIG_USB_WIFI_INTERFACE_NAME);
        res = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, gWifi.wifi_dev_info[dev_count].device_no, &pnp_dev_info);

        if(res != OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",res);
            strcpy(gWifi.wifi_dev_info[dev_count].wifi_interface_name,"\0");
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
        }
    }
    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");
    return res;

}

HDI_STATUS OSW_pnp_wifi_init(void)
{

#ifndef SHIM_USB_HOTPLUG_SUPPORT
    int res;
    UBYTE os_err;
    UBYTE dev_no = 101;
#endif  /*SHIM_USB_HOTPLUG_SUPPORT*/

    HDI_STATUS status = OK;
    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

#ifndef SHIM_USB_HOTPLUG_SUPPORT

    res = xwifi_initialise(USB_HOTPLUG_HELPER_DEVICE_PRIORITY);

    if(res != 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xwifi_initialise failed, returned %d",res);
        status = NOT_OK;
        return status ;
    }

    memset((void*)&gWifi, 0 , sizeof(gWifi));
    gWifi.fd                = -1;
    gWifi.num_scan_entries = 0;

    SHIM_InitialiseWifiDevInfo();
    SHIM_InitWifiDevNum(dev_no, TRUE);

    if((os_err = (UBYTE)OSAddTask(OSW_wifi_main, USB_HELPER_CLIENT_PRIORITY, NULL, USB_HELPER_CLIENT_STACK_SIZE)) != OS_NO_ERR)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't create OSW_pnp_main thread errno = %d", os_err);
        status = NOT_OK;
        return status;
    }
#endif  /*SHIM_USB_HOTPLUG_SUPPORT*/

    /*add check #ifndef SHIM_USB_HOTPLUG_WIFI_SUPPORT*/
    /* Create a thread to listen to the events from the hotplug helper library */


    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");
    return status;
}

#endif   /*SHIM_CONFIG_WIFI_SUPPORT*/

#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)

/************************************************************************
 *    HDI_STATUS OSW_pnp_init()
 *    FUNCTION   - This function is called during the HDIInit.
 *    INPUTS       -   None
 *    OUTPUTS    -   None
 ***********************************************************************/
HDI_STATUS OSW_pnp_init( void)
{
    UBYTE os_err;
    HDI_STATUS status=OK;
    int res =0;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    do
    {
        if(OSW_StorePartitionInit()!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_StorePartitionInit failed");
            return NOT_OK;
        }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
        if ( ( -1 == f_PNPFifoReadFd ) && ( -1 == f_PNPFifoWriteFd ) )
        {
            if(-1 == (status = SHIM_OSW_PNP_OpenFifo("/fifo/pnp_fifo", &f_PNPFifoReadFd,&f_PNPFifoWriteFd)) )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create FIFO hdmi_fifo, Error message :: %s (errno = %d) ",strerror(errno),errno);
                status= NOT_OK;
            }
        }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
      /* Create a fifo. This fifo is used for the communication of test information to the thread which performs the test*/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
        if( ( -1 == UsbMsdReadFifoFd ) && ( -1 == UsbMsdWriteFifoFd ) )
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
        {
            if((res=OpenFifo("/fifo/usb-msd", &UsbMsdReadFifoFd,&UsbMsdWriteFifoFd))==-1)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create FIFO 'usb-msd'");
                status = NOT_OK;
                break;
            }
        }
#endif /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */
        {
#ifdef SHIM_CONFIG_USB_DYNAMIC_BINDING
            /* Initialize the USB helper */
            res = xusb_initialise(USB_HELPER_DEVICE_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Xusb_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }
#endif /*SHIM_CONFIG_USB_DYNAMIC_BINDING */

            /* Initialize the Hotplug helper */
            res = xhotplug_initialise(USB_HOTPLUG_HELPER_DEVICE_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Xhotplug_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }

            ++gtotalPnpDevicesForEvents; /* polling for hot plug events */
#ifdef SHIM_USB_HOTPLUG_SUPPORT
#ifndef SHIM_CONFIG_USB_DYNAMIC_BINDING
            /* Initialize the USB helper */
            res = xusb_initialise(USB_HELPER_DEVICE_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Xusb_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }
#endif
#endif

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)  || defined(SHIM_ESATA_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
            /* Initialize the Storage helper */
            res = xstore_initialise();
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Xstore_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }
#endif

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)||defined(SHIM_CONFIG_WIFI_SUPPORT)
            /* Initialize the WiFi helper */
            res = xwifi_initialise(USB_HOTPLUG_HELPER_DEVICE_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xwifi_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }

            memset((void*)&gWifi, 0 , sizeof(gWifi));
            gWifi.fd                = -1;
            gWifi.num_scan_entries = 0;
            gWifi.scan_requested = FALSE;
            SHIM_InitialiseWifiDevInfo();
            SHIM_InitWifiDevNum(INVALID_WIFI_DEVICE_NUMBER, FALSE);
            ++gtotalPnpDevicesForEvents; /* polling for wifi events */
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)
            /* Initialize the serial helper */
            res = xserial_initialise(USB_HOTPLUG_HELPER_DEVICE_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xserial_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }
            gSerialDeviceConfig.isUsbModeSwitched = FALSE;
            if (tmpDeviceInfo.device.name == NULL)
            {
                tmpDeviceInfo.device.name = (char*) malloc (NDS_MAX_DEV_LENGTH);
                if (tmpDeviceInfo.device.name == NULL)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed, size %d",(NDS_MAX_DEV_LENGTH));
                    status = NOT_OK;
                    break;
                }
            }
#endif /* SHIM_USB_MODEM_SUPPORT */

#ifdef SHIM_PCM_HELPER_SUPPORT
            res = HDISHIMPcmInitialise();
            if(res!=0)
            {
            /*add error message*/
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDISHIMPcmInitialise failed ");
            }
            else
            {
            /*add success message*/
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDISHIMPcmInitialise success ");
            }
#endif

#ifdef SHIM_USB_TUNER_SUPPORT
            res =  xusb_tuner_initialise(USB_TUNER_HELPER_PRIORITY);
            if(res != 0)
            {
                USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_initialise failed, returned %d",res);
                status = NOT_OK;
                break;
            }
#endif /* SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_CONFIG_PREFERRED_STORAGE_DEVICE
/* SHIM_CONFIG_USB_STORAGE_DEVICE_PRIORITY would be defined to one of the below values in defines.mk (project specific).
   If this is not defined, NO_USB_PRIORITY would be used */
            switch (SHIM_CONFIG_PREFERRED_STORAGE_DEVICE)
            {
                case NO_PREFERRED_DEVICE:
                    gPreferredStorageDevice = NO_PREFERRED_DEVICE;
                    break;
                case USB_MSD_PREF:
                    gPreferredStorageDevice = USB_MSD_PREF;
                    break;
                case ESATA_PREF:
                    gPreferredStorageDevice = ESATA_PREF;
                    break;
                default:
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"defined is defined to an invalid value (%d), using NO_USB_PRIORITY",SHIM_CONFIG_PREFERRED_STORAGE_DEVICE);
                    gPreferredStorageDevice = NO_PREFERRED_DEVICE;
                    break;
           }
#endif

#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
            if(SHIM_CONFIG_TOTAL_STORAGE_DEVICES < 0)
            {
                USB_DBG(ALL_FEATURES,LOG_ERROR,"Wrong configuration of total storage devices= %d", SHIM_CONFIG_TOTAL_STORAGE_DEVICES);
            }
            else
            {
                gMaxStorageDevices = SHIM_CONFIG_TOTAL_STORAGE_DEVICES;
                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG," configuration of total storage devices= %d", SHIM_CONFIG_TOTAL_STORAGE_DEVICES);
            }
#endif
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)  || defined(SHIM_USB_MODEM_SUPPORT) || defined (SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
            if (isDeviceCfgRead == FALSE)
            {
                SHIMResetUsbConfig();
                res = SHIMGetUsbDeviceConfig();
                if(res < 0)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetUsbDeviceConfig failed");
                    status = NOT_OK;
                }
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"device.cfg file is already opened!! Need not open usb.cfg file\n");
            }
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT *|| SHIM_USB_MODEM_SUPPORT */

            /* Create a thread to listen to the events from the hotplug helper library */

            if((os_err = (UBYTE)OSAddTask(OSW_pnp_main, USB_HELPER_CLIENT_PRIORITY, NULL, USB_HELPER_CLIENT_STACK_SIZE)) != OS_NO_ERR)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't create OSW_pnp_main thread errno = %d", os_err);
                status = NOT_OK;
                break;
            }
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
            else
            {
                if ( FALSE == IsBoxWakupFromPstandbySuspend )
                {
#ifdef SHIM_CONFIG_USB_MSD_RW_THROUGHPUT
             /* Create a thread to perform the requested test operation */
                    if((os_err = (UBYTE)OSAddTask(OSW_msdTest_main, USB_MSD_TEST_PRIORITY, NULL, USB_MSD_TEST_STACK_SIZE)) != OS_NO_ERR)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't create OSW_msdTest_main thread errno = %d", os_err);
                        status = NOT_OK;
                        break;
                    }
#else
                    res = SHIMGetMaskDeviceConfiguration();
                    if(res < 0)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetMaskDeviceConfiguration failed");
                        status = NOT_OK;
                    }
#endif /* SHIM_CONFIG_USB_MSD_RW_THROUGHPUT */
                }
                else
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IsBoxWakupFromPstandbySuspend[%u]\n", IsBoxWakupFromPstandbySuspend);
                }
            }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
        }
    }while(0);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
   return status;
}

#elif defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
HDI_STATUS OSW_pnp_init( void)
{
    HDI_STATUS status = OK;

    int res=0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(OSW_StorePartitionInit()!=0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_StorePartitionInit failed");
        return NOT_OK;
    }
    res = xstore_initialise();

    if(res != 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Xstore_initialise failed, returned %d",res);
        return NOT_OK;
    }
     /*Initialize the device number table */
    memset(f_DeviceNumberTpl,0xFF,sizeof(f_DeviceNumberTpl));
    res=handle_cold_plugged_devices();
    if(res==0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Handle cold plug devices successfull");
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"handle cold plug devies failed");
        status = NOT_OK;
    }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    if ( ( -1 == f_PNPFifoReadFd ) && ( -1 == f_PNPFifoWriteFd ) )
    {
        if(-1 == (status = SHIM_OSW_PNP_OpenFifo("/fifo/pnp_fifo", &f_PNPFifoReadFd,&f_PNPFifoWriteFd)) )
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create FIFO hdmi_fifo, Error message :: %s (errno = %d) ",strerror(errno),errno);
            status= NOT_OK;
        }
    }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %d",status);
    return status;
}
#endif


/************************************************************************
 *    HDI_STATUS ()
 *    FUNCTION   -
 *    INPUTS       -   None
 *    OUTPUTS    -   None
 ***********************************************************************/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
void OSW_pnp_close( void)
{
#ifdef    SHIM_CONFIG_POWER_HELPER_SUPPORT
    UBYTE err;
#endif /*SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT*/
    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_WIFI_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
    SHIM_OSW_PNP_WriteFifo(SHIM_POLL_SUSPEND);
#endif
#ifdef  SHIM_CONFIG_POWER_HELPER_SUPPORT
    OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
        return;
    }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#ifdef SHIM_USB_TUNER_SUPPORT
    xusb_tuner_terminate();
#endif /* SHIM_USB_TUNER_SUPPORT */
#ifdef SHIM_PCM_HELPER_SUPPORT
    xpcm_terminate();
#endif /* SHIM_PCM_HELPER_SUPPORT */
#if defined(SHIM_USB_MODEM_SUPPORT)
    xserial_terminate();
#endif /* SHIM_USB_MODEM_SUPPORT */
#if defined(SHIM_CONFIG_WIFI_SUPPORT)
#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
    SHIM_WiFi_WriteFifo(SHIM_POLL_SUSPEND);
#ifdef  SHIM_CONFIG_POWER_HELPER_SUPPORT
    OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
        return;
    }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
    gNotifiedWifiDevicesCount = 0;
    xwifi_terminate();
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */
#endif /* SHIM_CONFIG_WIFI_SUPPORT */

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)  || defined(SHIM_ESATA_SUPPORT) ||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
    xstore_terminate();
#endif
#ifdef SHIM_USB_HOTPLUG_SUPPORT
#ifdef SHIM_CONFIG_USB_DYNAMIC_BINDING
    xhotplug_terminate();
    xusb_terminate();
#else
    xusb_terminate();
    xhotplug_terminate();
#endif /* SHIM_CONFIG_USB_DYNAMIC_BINDING */
#endif /* SHIM_USB_HOTPLUG_SUPPORT */
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}
#else
void OSW_pnp_close( void)
{

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)  || defined(SHIM_ESATA_SUPPORT)
    xstore_terminate();
#endif

#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
    xhotplug_terminate();
    xusb_terminate();
#endif

#if defined(SHIM_CONFIG_WIFI_SUPPORT)
    xwifi_terminate();
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)
    xserial_terminate();
#endif /* SHIM_USB_MODEM_SUPPORT */

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
/************************************************************************
 *    OSW_STATUS SHIMOpenAndReadDeviceInformation(char *path,char *value, int length)
 *    FUNCTION   -   This function will open the file and return the contents in the value.
 *    INPUTS       -   path, length
 *    OUTPUTS    -   value
 ***********************************************************************/
static OSW_STATUS SHIMOpenAndReadDeviceInformation(char *path,char *value, int length)
{
    char buf[MAX_USB_VENDOR_OR_PRODUCT_LENGTH]="";
    int status=OSW_OK;
    int bufferLength;
    FILE *fd;
    int i;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    /* Validate input parameters */
    if (!path || !value)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Null value passed as arguments");
        return OSW_NOT_OK;
    }

    /* Open the device */
    fd = fopen(path,"r");
    if (!fd)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening %s failed, errno %d",path,errno);
        return OSW_NOT_OK;
    }

    /* Read a single line at a time and from that string get the string */
    if (fgets(buf,MAX_USB_VENDOR_OR_PRODUCT_LENGTH,fd))
    {
        bufferLength = strlen(buf);

        /* Validate if the length of the buffer passed is sufficient to hold the value */
        if (length <= bufferLength
            || bufferLength > MAX_USB_VENDOR_OR_PRODUCT_LENGTH)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Length of the string passed (%d) is not sufficient to copy the value",length);
            /* Close the device */
            fclose(fd);
            return OSW_NOT_OK;
        }

        strncpy(value,buf,bufferLength);
        for (i=bufferLength-1;i>=1;i--)
        {
            /* Skip the white spaces and '\n' character at the end */
            if ((value[i] != ' ') && (value[i]!='\n'))
            {
                break;
            }
        }
        value[i+1]='\0';
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not read the information from the device");
        status = OSW_NOT_OK;
    }

    /* Close the device */
    fclose(fd);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);

    return status;
}

/************************************************************************
 *    OSW_STATUS SHIMgetVendorAndManufacturer(char *deviceName, char *vendor_name, int length)
 *    FUNCTION   - This function will return the vendor and the manufacturer name of the device.
 *    INPUTS       -   deviceName, length
 *    OUTPUTS    -   vendor_name
 ***********************************************************************/
static OSW_STATUS SHIMgetVendorAndManufacturer(char *deviceName, char *vendor_name, int length)
{
    char sysFsDevicepath[SYSFS_PATH_LENGTH]; /*maximum is 28 (the length of sysfs path is fixed */
    OSW_STATUS status=OSW_OK;
    uint32_t stringLength;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    /* Validate if the deviceName is a proper string which starts with /dev/ */
    if (!strstr(deviceName,"/dev/"))
    {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device name does not start with \"dev\" ");
      return OSW_NOT_OK;
    }

    /* Frame the path to the vendor information in the sysfs filesystem */
    sprintf(sysFsDevicepath,"/sys/block/%s/device/vendor",deviceName+strlen("/dev/"));
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sysFsDevicepath for Vendor Information = %s",sysFsDevicepath);

   /* Open the file and read the vendor information */
    status=SHIMOpenAndReadDeviceInformation(sysFsDevicepath, vendor_name, length);
    if(status == OSW_OK)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Value of the vendor = %s, length = %d \r\n", vendor_name, strlen(vendor_name));

      /* Frame the path to the model-id information in the sysfs filesystem */
        sprintf(sysFsDevicepath,"/sys/block/%s/device/model",deviceName+strlen("/dev/"));
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sysFsDevicepath for Model Information = %s \r\n",sysFsDevicepath);

      /* Open the file and read the model-id information. We are framing the vendor_name as "vendor [model]" */
        strcat(vendor_name," [");
        stringLength = strlen(vendor_name);
        status=SHIMOpenAndReadDeviceInformation(sysFsDevicepath, vendor_name+stringLength,(length-stringLength));

        if(status == OSW_OK
        && (length-strlen(vendor_name)) >= TERMINATOR_STRING_LENGTH_FOR_VERNDOR_NAME )
        {
            strcat(vendor_name,"]");
        }
    }
        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
   return status;
}
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */

/************************************************************************
 *    OSW_STATUS SHIMgetUSBDevName(int device_no, char *name, int name_length)
 *    FUNCTION   - This function will return the usb device name mapped to the device number.
 *    INPUTS       -   device_no, name_length
 *    OUTPUTS    -   name
 ***********************************************************************/
OSW_STATUS SHIMgetUSBDevName(int device_no, char *name, int name_length)
{
    OSW_STATUS status=OSW_OK;
    SHIM_DEV_INFO *devInfo=NULL;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device No - %d NameLength - %d",device_no,name_length);
    devInfo = SHIMgetDeviceFromList_byDeviceNo(device_no);
    if (devInfo == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No device found");
        status = OSW_NOT_OK;
    }
    else
    {
        if (name_length >= devInfo->pnpDevInfo->bus.usb.device_name_length)
        {
            memcpy(name, devInfo->pnpDevInfo->bus.usb.device_name, devInfo->pnpDevInfo->bus.usb.device_name_length);
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Length of the buffer passed is not sufficient to hold the name of the device");
            status = OSW_NOT_OK;
        }
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return status - %d",status);
    return status;
}

/************************************************************************
 *    OSW_STATUS freeShimDevInfo(SHIM_DEV_INFO *pshim_dev_info)
 *    FUNCTION   - This function frees the memory allocated to device information
 *    INPUTS       -  pshim_dev_info
 *    OUTPUTS    -   none
 ***********************************************************************/
void freeShimDevInfo(SHIM_DEV_INFO *pshim_dev_info)
{
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if (pshim_dev_info == NULL
            || pshim_dev_info->pnpDevInfo == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim device info parameter is NULL");
        return;
    }

    /* For index re-using */
    if(pshim_dev_info->device_no != 0xFF)
    {
     f_DeviceNumberTpl[pshim_dev_info->device_no] = 0xFF;
    }

    if(pshim_dev_info->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB)
    {
        if(pshim_dev_info->pnpDevInfo->bus.usb.serial_number != NULL)
        {
            free(pshim_dev_info->pnpDevInfo->bus.usb.serial_number );
            pshim_dev_info->pnpDevInfo->bus.usb.serial_number  = NULL;
        }

        if(pshim_dev_info->pnpDevInfo->bus.usb.device_name != NULL)
        {
            free(pshim_dev_info->pnpDevInfo->bus.usb.device_name);
            pshim_dev_info->pnpDevInfo->bus.usb.device_name  = NULL;
        }

        if(pshim_dev_info->pnpDevInfo->bus.usb.vendor_name != NULL)
        {
            free(pshim_dev_info->pnpDevInfo->bus.usb.vendor_name);
            pshim_dev_info->pnpDevInfo->bus.usb.vendor_name  = NULL;
        }
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Freed Shim device info for USB device");
    }
    else if(pshim_dev_info->pnpDevInfo->bus_type == OSW_BUS_TYPE_SATA)
    {
        if(pshim_dev_info->pnpDevInfo->bus.sata_info.device_name != NULL)
        {
            free(pshim_dev_info->pnpDevInfo->bus.sata_info.device_name);
            pshim_dev_info->pnpDevInfo->bus.sata_info.device_name = NULL;
        }
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Freed Shim device info for eSATA device");
    }
    else
     {
         USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid bus type");
         return;
     }

    free(pshim_dev_info->pnpDevInfo);
    pshim_dev_info->pnpDevInfo = NULL;
    free(pshim_dev_info);
    pshim_dev_info = NULL;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}

/************************************************************************
 *    OSW_STATUS SHIMaddDeviceToList(char *deviceName, SHIM_DEV_INFO* pdevInfo)
 *    FUNCTION   - This function adds the device information of the new
                     device in the list
 *    INPUTS       -  device name, pshim_dev_info
 *    OUTPUTS    -   none
 ***********************************************************************/

OSW_STATUS SHIMaddDeviceToList(char *deviceName, SHIM_DEV_INFO* pdevInfo)
{
    shim_devices_t *node =NULL;
    shim_devices_t *temp;
    int count = 0;
    OSW_STATUS retval = OSW_OK;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"device %s",deviceName);
    do
    {

        if (deviceName == NULL || pdevInfo == NULL)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error");
            retval = OSW_NOT_OK;
            break;
        }
        node=malloc(sizeof(shim_devices_t));
        if (!node)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Memory !!!");
            retval = OSW_NOT_OK;
            break;
        }

        /* Populate the data structure */
        node->pDeviceName = malloc(NDS_MAX_DEV_LENGTH);
        if (node->pDeviceName == NULL)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Memory !!!");
            free(node);
            node = NULL;
            retval = OSW_NOT_OK;
            break;
        }
        memset(node->pDeviceName,0,NDS_MAX_DEV_LENGTH);
        memcpy(node->pDeviceName,deviceName,strlen(deviceName));

        node->devInfo = pdevInfo;
        node->next = NULL;

        if (!deviceInfoList)
        {   /* List is empty */
            deviceInfoList = node;
        }
        else
        {   /* List is not empty. Add the node to the end of the list */
            temp = deviceInfoList;
            count++;
            while(temp->next)
            {
                temp = temp->next;
                count++;
            }
            temp->next = node;
        }
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"added  dev ( %s ) at position %d in the dev list ",deviceName,count);
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," retval - %d",retval);
    return retval;
}
/************************************************************************
 *    OSW_STATUS SHIMremoveDeviceFromList(char *deviceName)
 *    FUNCTION   - This function removes the device from the list
 *    INPUTS       -  device name
 *    OUTPUTS    -   none
 ***********************************************************************/

OSW_STATUS SHIMremoveDeviceFromList(char *deviceName)
{
    shim_devices_t *temp=NULL;
    shim_devices_t *prev=NULL;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"for device %s ",deviceName);

    if (deviceName == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error. DeviceName is null");
        return OSW_NOT_OK;
    }

    /* Check if the list is empty */
    if (!deviceInfoList)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device List is null");
        return OSW_NOT_OK;
    }

    /* Search the list and remove */
    temp = deviceInfoList;
    while (temp)
    {
        if (strcmp(temp->pDeviceName, deviceName) == 0)
        {
            if (temp == deviceInfoList)
            {   /* First node in the list matches */
                deviceInfoList = temp->next; /* move head to the next node */
            }
            else
            {
                prev->next = temp->next; /*link prev and next nodes*/
            }

            /*free the current node*/
            freeShimDevInfo(temp->devInfo);
            temp->devInfo = NULL;

            if(temp->pDeviceName)
            {
                free(temp->pDeviceName);
                temp->pDeviceName = NULL;
            }

            free(temp);
            temp = NULL;
            USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Removed  dev ( %s) at position %d from the dev list ",deviceName,count);
            return OSW_OK;
        }
        else
        {
            prev = temp;
            temp = temp->next;
            count++;
        }
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Device Not found in the list");
    return OSW_NOT_OK;
}


/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetDeviceFromList(char *deviceName)
 *    FUNCTION   - This function returns the device information from the list
 *    INPUTS       -  device name
 *    OUTPUTS    -   none
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetDeviceFromList(char *deviceName)
{
    shim_devices_t *temp;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," for device : %s",deviceName);

    if (deviceName == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error. DeviceName is null");
        return NULL;
    }

    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"node  pdeviceName = %s strlen = %d",temp->pDeviceName,strlen(deviceName));
        if (strcmp(temp->pDeviceName, deviceName) == 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device ( %s ) found at ( %d ) position in the list ",temp->pDeviceName,count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Device Not found in the list..");
    return NULL;
}


/************************************************************************
 *    SHIM_DEV_INFO* SHIMupdateDeviceNameToList(char *deviceName, SHIM_DEV_INFO *pDevInfo)
 *    FUNCTION   - This function updates the device information from the list
 *    INPUTS       -  device name, pnpDevInfo
 *    OUTPUTS    -   none
 ***********************************************************************/
BOOLEAN SHIMupdateDeviceToList(char *deviceName, SHIM_DEV_INFO *pDevInfo)
{
    shim_devices_t *temp;
    int count = 0;
    BOOLEAN isDeviceUpdated = FALSE;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," for device : %s device_no: %d",deviceName, pDevInfo->device_no);

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"node  pdeviceName = %s strlen = %d device_no: %d",temp->pDeviceName,strlen(deviceName), pDevInfo->device_no);
        if(temp->devInfo->pnpDevInfo->bus.usb.vendor_id  == pDevInfo->pnpDevInfo->bus.usb.vendor_id
            && temp->devInfo->pnpDevInfo->bus.usb.product_id == pDevInfo->pnpDevInfo->bus.usb.product_id
            && temp->devInfo->pnpDevInfo->bus.usb.device_class== pDevInfo->pnpDevInfo->bus.usb.device_class
            && temp->devInfo->device_no == pDevInfo->device_no)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"current device name(%s) updated device name(%s)",temp->pDeviceName,deviceName);
            strcpy(temp->pDeviceName, deviceName);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"updated Device name(%s) ",temp->pDeviceName);
            isDeviceUpdated = TRUE;
            return isDeviceUpdated;
        }
        temp = temp->next;
        count++;
    }

    if (isDeviceUpdated == FALSE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Device Not found in the list..");
    }

    return isDeviceUpdated;
}

#ifdef SHIM_PCM_HELPER_SUPPORT
/************************************************************************
 *      SHIM_DEV_INFO* SHIMgetAudioDeviceFromList()
 *    FUNCTION   - This function returns the device information of the
                     audio device from the list
 *    INPUTS       -  deviceName
 *    OUTPUTS    -   SHIM_DEV_INFO
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetAudioDeviceFromList(char *deviceName)
{
    shim_devices_t *temp;
    int count = 0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        if(temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB
            && temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_SOUND_DEVICE_CLASS)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device ( %s ) found at ( %d ) position in the list ",temp->pDeviceName,count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Audio Device Not found in the list..");
    return NULL;
}
#endif


#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT

/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetBluetoothDeviceFromList()
 *    FUNCTION   - This function returns the device information of the
                    Bluetooth device from the list
 *    INPUTS       -  devType
 *    OUTPUTS    -   SHIM_DEV_INFO
 ***********************************************************************/
static SHIM_DEV_INFO* SHIMgetBluetoothDeviceFromList(OSW_USB_DEV_TYPE devType)
{
    shim_devices_t *temp;
    int count = 0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devType:%d",devType);
    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "bus_type: %d VendorId: %#x ProductId: %#x Class: %d usb_devtype: %d Device ( %s )",
                temp->devInfo->pnpDevInfo->bus_type,
                temp->devInfo->pnpDevInfo->bus.usb.vendor_id,
                temp->devInfo->pnpDevInfo->bus.usb.product_id,
                temp->devInfo->pnpDevInfo->bus.usb.device_class,
                temp->devInfo->pnpDevInfo->bus.usb.usb_devtype,
                temp->pDeviceName);

        if(temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB
            && temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_WIRELESS_CONTROLLER_CLASS
            && temp->devInfo->pnpDevInfo->bus.usb.usb_devtype == devType /* network or wifi device or usb tuner device*/
            && temp->devInfo->bIsEventPosted == FALSE ) /* when there is a multiple device find the unposted device */
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) found at ( %d ) position in the list ",devType, count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Tuner Device type(%d)Not found in the list..", devType);
    return NULL;
}

#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
/************************************************************************
 *      SHIM_DEV_INFO* IsUSBCamDevicePresentInDeviceList()
 *    FUNCTION   - This function returns the boolean to indicate if the device is in the list.
 *    INPUTS       -  deviceName
 *    OUTPUTS    -   BOOLEAN
 ***********************************************************************/

static BOOLEAN IsUSBCamDevicePresentInDeviceList(char *deviceName)
{
    shim_devices_t *temp;
    BOOLEAN usbDevPresent= FALSE;

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"deviceName[%s] ", deviceName);

    if(deviceInfoList)
    {
        temp = deviceInfoList;
        while(temp)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"temp->pDeviceName[%s] ", temp->pDeviceName);
            if(strncmp(deviceName, temp->pDeviceName, 11) == 0)
            {
                usbDevPresent = TRUE;
                break;
            }
            temp = temp->next;
        }
    }

    return usbDevPresent;
}

/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetUnPostedCamDeviceFromList()
 *    FUNCTION   -   This function returns the device information of the
 *                   CAM device from the list which has not been posted.
 *    INPUTS     -   deviceName
 *    OUTPUTS    -   SHIM_DEV_INFO
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetUnPostedCamDeviceFromList(char *deviceName)
{
    shim_devices_t *temp;
    int count = 0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) at ( %d ) position in the list ",temp->devInfo->pnpDevInfo->bus_type,count);
        if((temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB) && \
            (temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_CAM_DEVICE_CLASS) && \
            (temp->devInfo->bIsEventPosted == FALSE))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) Device ( %s ) found at ( %d ) position in the list ",temp->devInfo->pnpDevInfo->bus_type, temp->pDeviceName,count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"UnPosted CAM Device Not found in the list..");
    return NULL;
}


/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetCamDeviceFromList()
 *    FUNCTION   - This function returns the device information of the
 *                    CAM device from the list
 *    INPUTS     -  deviceName
 *    OUTPUTS    -   SHIM_DEV_INFO
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetCamDeviceFromList(char *deviceName)
{
    shim_devices_t *temp;
    int count = 0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) at ( %d ) position in the list ",temp->devInfo->pnpDevInfo->bus_type,count);
        if((temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB) && \
            (temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_CAM_DEVICE_CLASS))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) Device ( %s ) found at ( %d ) position in the list ",temp->devInfo->pnpDevInfo->bus_type, temp->pDeviceName,count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"CAM Device Not found in the list..");
    return NULL;
}

#endif  /* SHIM_USBCAM_DEVICE_SUPPORT */

/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetVendorSpecificDeviceFromList()
 *    FUNCTION   - This function returns the device information of the
                    network device from the list
 *    INPUTS       -  devType
 *    OUTPUTS    -   SHIM_DEV_INFO
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE devType)
{
    shim_devices_t *temp;
    int count = 0;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devType:%d",devType);
    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "VendorId: %#x ProductId: %#x Class: %d usb_devtype: %d Device ( %s )",
                temp->devInfo->pnpDevInfo->bus.usb.vendor_id,
                temp->devInfo->pnpDevInfo->bus.usb.product_id,
                temp->devInfo->pnpDevInfo->bus.usb.device_class,
                temp->devInfo->pnpDevInfo->bus.usb.usb_devtype,
                temp->pDeviceName);
        /* Device class for new Vodafone USB ethernet dongle is not vendor specific, so adding communication device class. Currently
            USB_COMMUNICATION_DEVICE_CLASS and USB_VENDOR_SPECIFIC_CLASS is treated the same */
        if(temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB
            && ((temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_VENDOR_SPECIFIC_CLASS)
                || (temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_COMMUNICATION_DEVICE_CLASS)
                || (temp->devInfo->pnpDevInfo->bus.usb.device_class == USB_CAM_DEVICE_CLASS))
            && temp->devInfo->pnpDevInfo->bus.usb.usb_devtype == devType /* network or wifi device or usb tuner device*/
            && temp->devInfo->bIsEventPosted == FALSE ) /* when there is a multiple device find the unposted device */
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceType ( %d ) found at ( %d ) position in the list ",devType, count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Tuner Device type(%d)Not found in the list..", devType);
    return NULL;
}



// USB Tuner

/************************************************************************
 *    SHIM_DEV_INFO* SHIMgetDeviceFromList_byDeviceNo(int deviceNo)
 *    FUNCTION   - This function returns the device information of the
                device from the list that corresponds to the device number
 *    INPUTS       -  device number
 *    OUTPUTS    -   none
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetDeviceFromList_byDeviceNo(int deviceNo)
{
    shim_devices_t *temp;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," device number : %d",deviceNo);

    if(deviceInfoList == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"List is NULL ");
        return NULL;
    }

    temp = deviceInfoList;
    while(temp)
    {
        if(temp->devInfo->device_no == deviceNo)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device : ( %d ) found at ( %d ) position in the list ",deviceNo,count);
            return temp->devInfo;
        }
        temp = temp->next;
        count++;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Device Not found in the list.. ");
    return NULL;
}

/************************************************************************
 *    int SHIMgetUnPostedDeviceCount()
 *    FUNCTION   - This function returns the number of devices that are
                connected to the STB but the event for the same is not posted
                to the higher layers
 *    INPUTS       -  none
 *    OUTPUTS    -   none
 ***********************************************************************/
int SHIMgetUnPostedDeviceCount(void)
{
    shim_devices_t *temp;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    temp = deviceInfoList;

    while(temp)
    {
        if ((temp->devInfo->bIsDeviceMasked == FALSE)
            && (temp->devInfo->bIsEventPosted == FALSE)
            && (temp->devInfo->bIsValidDevice == TRUE))
        {
            count++;
        }
        temp=temp->next;
    }

     USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," with UnPostedDeviceCount = %d",count);
    return count;
}

/************************************************************************
 *      SHIM_DEV_INFO* SHIMgetUnPostedDeviceInfo()
 *    FUNCTION   - This function returns the device information about the
                 device that is connected to the STB but the event for which
                 has not been posted to core.
 *    INPUTS       -  none
 *    OUTPUTS    -   none
 ***********************************************************************/
SHIM_DEV_INFO* SHIMgetUnPostedDeviceInfo(void)
{
    shim_devices_t *temp;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Entering getUnPostedDeviceInfo");

    temp = deviceInfoList;
    while(temp)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"devname = (%s) posted = %d",temp->pDeviceName,temp->devInfo->bIsEventPosted);
        if(temp->devInfo->pnpDevInfo->bus_type == OSW_BUS_TYPE_USB)
        {
            if ((temp->devInfo->bIsDeviceMasked == FALSE)
                && (temp->devInfo->bIsEventPosted == FALSE)
                && (temp->devInfo->bIsValidDevice == TRUE)
                && ( time(NULL)  > ( temp->devInfo->hotplug_ts + 20)))
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UnPostedDeviceNode found at position (%d) in the list",count);
                return temp->devInfo;
            }
        }
        temp=temp->next;
        count++;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"No UnPostedDeviceInfo. All Devices in the list are posted to core.");
    return NULL;
}

#if defined (SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)

/* Swaps the character at location x and location x+1 */
#define swap_chars(x) \
{                       \
    char t = *x;        \
    *x = *(x + 1);      \
    *(x + 1) = t;       \
}

/* Removes the leading white spaces and returns the string*/
int ata_identify_format_string(char *s, int n)
{
    int i = 0, j = 0;
    char *tmp = s;

    for(i = 0; tmp[i] == 0x20; i++);

    if(i)
    {
        for(j = 0; i < n; i++, j++)
        {
            s[j] = s[i];
        }
        if(j < n)
        {
            s[j] = '\0';
            return 0;
        }
    }
    else
        s[n-1] = '\0';
    return 1;
}

/************************************************************************
 *      static OSW_STATUS ata_identify(DeviceName *pDeviceName,OSW_SATA_DEV_INFO *pSata_dev_info)
 *    FUNCTION   - This function perfoms the necessary actions to obtain the details about the
                 SATA device connected to the STB. The following steps are performed.
                 1. ATA pass-through command is sent to the helpers.
                 2. The output buffer received from the drivers contains all data combined.
                     This needs to be separated and formatted.
                 3. Serial Number available from characters 20-39 (size 20)
                     Firmware Number available from characters 46-53 (size 8)
                     Model Number available from characters 54-93 (size 40)
                 4. Remove leading whitespaces
                 5. Swap the alternate characters to maintain Endian-ness.
                 (for more information, see ata mechanism)
 *    INPUTS       -  DeviceName *pDeviceName,OSW_SATA_DEV_INFO *pSata_dev_info
 *    OUTPUTS    -   OSW_OK/OSW_NOT_OK
 ***********************************************************************/
static OSW_STATUS ata_identify(DeviceName *pDeviceName,OSW_SATA_DEV_INFO *pSata_dev_info)
{
    OSW_STATUS retval = OSW_OK;
    int ret;
    uint8_t *buff = NULL;
    XStoreDeviceInfo myXStoreDeviceInfo;
    XStoreATAInRegisters myXStoreATAInRegisters;
    XStoreATAOutRegisters myXStoreATAOutRegisters;
    XStoreATADeviceCommand myXStoreATADeviceCommand;
    int buf_size = DEFAULT_BUF_SIZE;
    char *p;
    int i;
    UBYTE serial_num[20];
    UBYTE firmware[8];
    UBYTE model_num[40];
    UBYTE manufacturer[20];
    char loc_buffer[20];

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    if (pDeviceName == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device Name parameter is NULL");
        return OSW_NOT_OK;
    }
    if (pSata_dev_info == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"pSata_dev_info parameter is NULL");
        return OSW_NOT_OK;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device : %s",pDeviceName->name);

    do
    {
        memset(&myXStoreDeviceInfo, 0, sizeof(XStoreDeviceInfo));
        memset(&myXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
        memset(&myXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
        memset(&myXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));

        buff = (uint8_t *)malloc(buf_size);
        if ( buff  == NULL )
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed for buff of size = %d\n",buf_size);
            retval = OSW_NOT_OK;
            break;
        }

        myXStoreDeviceInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        if ( myXStoreDeviceInfo.device.name  == NULL )
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed for device info device name of size = %d",NDS_MAX_DEV_LENGTH);
            retval = OSW_NOT_OK;
            break;
        }

        strncpy(myXStoreDeviceInfo.device.name, pDeviceName->name, NDS_MAX_DEV_LENGTH);
        myXStoreDeviceInfo.device.name[NDS_MAX_DEV_LENGTH-1]='\0';
        myXStoreDeviceInfo.device.length = MIN((NDS_MAX_DEV_LENGTH),pDeviceName->length);

        myXStoreATADeviceCommand.inAtaRegs = &myXStoreATAInRegisters;
        myXStoreATADeviceCommand.outAtaRegs = &myXStoreATAOutRegisters;

        myXStoreATADeviceCommand.outBuffer = buff;
        myXStoreATADeviceCommand.dataLength = buf_size;

        myXStoreATAInRegisters.commandReg = (uint8_t )XSTORE_ATA_IDENTIFY_DEVICE;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"call xstore_passthrough() for %s with command code = 0x%x", myXStoreDeviceInfo.device.name, XSTORE_ATA_IDENTIFY_DEVICE);

        ret = xstore_passthrough(&myXStoreDeviceInfo, (void *)&myXStoreATADeviceCommand);
        if (ret != 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_passthrough() failed, errno = %d", errno);
            retval = OSW_NOT_OK;
            break;
        }

        /*Process and Print Serial Number, firmware and Model Number of the Device */
        p = (char *)myXStoreATADeviceCommand.outBuffer;

        /*for(j=0,i=20;j<20 && i<40;i++,j++)
            serial_num[j]=p[i];*/
        memcpy(serial_num,&p[20],20);

        for(i = 0; i < 20; i+=2)
            swap_chars((serial_num + i));

        ata_identify_format_string((char *)serial_num, sizeof(serial_num));
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"serial num: %s",serial_num);

        /*for(j=0,i=46;j<8 && i<54;i++,j++)
            firmware[j]=p[i];*/
        memcpy(firmware,&p[46],8);

        for(i = 0; i < 8; i+=2)
            swap_chars((firmware + i));

        ata_identify_format_string((char *)firmware, sizeof(firmware));
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"firmware: %s",firmware);

/*      for(j=0,i=54;j<40 && i<94;i++,j++)
            model_num[j]=p[i];*/

        memcpy(model_num,&p[54],40);

        for(i = 0; i < 40; i+=2)
            swap_chars((model_num + i));

        ata_identify_format_string((char *)model_num, sizeof(model_num));
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"model_num: %s",model_num);

        memset(manufacturer,0,sizeof(manufacturer));
        memset(loc_buffer,0,sizeof(loc_buffer));
        memset(pSata_dev_info->manufacturer,0,sizeof(pSata_dev_info->manufacturer));

        memcpy(manufacturer,&p[216],8);
          for(i = 0; i < 8; i+=2)
        swap_chars((manufacturer + i));
        ata_identify_format_string((char *)manufacturer, sizeof(manufacturer));
        sprintf(loc_buffer,"%02x%02x%02x%02x%02x%02x%02x%02x",manufacturer[0],manufacturer[1],manufacturer[2],
        manufacturer[3],manufacturer[4],manufacturer[5],manufacturer[6],manufacturer[7]);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"manufacturer: %s",loc_buffer);
        strcpy((char *)pSata_dev_info->manufacturer,loc_buffer);

        memcpy(pSata_dev_info->model_number,model_num,40);
        memcpy(pSata_dev_info->firmware_revision_number,firmware,8);
        memcpy(pSata_dev_info->serial_number,serial_num,20);

        if ( pSata_dev_info->device_name == NULL )
        {
            pSata_dev_info->device_name = (UBYTE *)malloc(NDS_MAX_DEV_LENGTH);
            if ( pSata_dev_info->device_name  == NULL )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed for device info device name of size = %d",NDS_MAX_DEV_LENGTH);
                retval = OSW_NOT_OK;
                break;
            }
        }

        strncpy((char *)pSata_dev_info->device_name, pDeviceName->name, NDS_MAX_DEV_LENGTH);
        pSata_dev_info->device_name[NDS_MAX_DEV_LENGTH] = '\0';
        pSata_dev_info->device_name_length = MIN((NDS_MAX_DEV_LENGTH),pDeviceName->length);

    }while(0);

    if ( myXStoreDeviceInfo.device.name  != NULL )
    {
        free(myXStoreDeviceInfo.device.name);
        myXStoreDeviceInfo.device.name = NULL;
    }

    if ( buff  != NULL )
    {
        free(buff);
        buff = NULL;
    }
     USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval=%d",retval);
    return retval;
}
#endif


#ifdef SHIM_USB_HOTPLUG_SUPPORT
/************************************************************************
 *    OSW_STATUS FormCoreUSBEvent( const XUSBDeviceInfo *dev,
 *                                    OSW_PNP_DEV_INFO *pnp_dev)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from USB Device Info.
 *    INPUTS       -   dev
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
static OSW_STATUS FormCoreUSBEvent( const XUSBDeviceInfo *dev, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS status = OSW_OK;
    BOOLEAN isDeviceFound = FALSE;

#if defined (SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined (SHIM_USB_TUNER_SUPPORT) || defined (SHIM_USBCAM_DEVICE_SUPPORT)
    USHORT devIndex;
#endif/*#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || define (SHIM_USB_TUNER_SUPPORT)*/

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    if (dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device parameter is NULL");
        return OSW_NOT_OK;
    }
    if (pnp_dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PNP Device Info parameter is NULL");
        return OSW_NOT_OK;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device Name - %s",dev->device.name);
    pnp_dev->bus_type = OSW_BUS_TYPE_USB;

    /* For the complete list of device classes you can refer the USB specification */
    pnp_dev->bus.usb.device_class = dev->class;
    pnp_dev->bus.usb.sub_class = dev->subClass;
    pnp_dev->bus.usb.product_id = dev->productId;
    pnp_dev->bus.usb.vendor_id = dev->vendorId;
    pnp_dev->bus.usb.protocol = dev->protocol;
    pnp_dev->bus.usb.serial_number_length = strlen(dev->serialNumber);

    if (dev->busSpeed == XUSB_DEVICE_BUS_SPEED_LOW)
        pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_LOW;
    else if (dev->busSpeed == XUSB_DEVICE_BUS_SPEED_FULL)
        pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_FULL;
    else if (dev->busSpeed == XUSB_DEVICE_BUS_SPEED_HIGH)
        pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_HIGH;
    else if (dev->busSpeed == XUSB_DEVICE_BUS_SPEED_SUPER)
        pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_SUPER;

    pnp_dev->bus.usb.serial_number = malloc(pnp_dev->bus.usb.serial_number_length+1);
    if(pnp_dev->bus.usb.serial_number == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.serial_number failed",pnp_dev->bus.usb.serial_number_length+1);
        status = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.serial_number,0,pnp_dev->bus.usb.serial_number_length+1);
        memcpy(pnp_dev->bus.usb.serial_number,dev->serialNumber,pnp_dev->bus.usb.serial_number_length);
    }

    switch (dev->class)
    {
        case USB_MSD_DEVICE_CLASS:
        case USB_WMS_DEVICE_CLASS:
            pnp_dev->bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_MSD;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
            if((dev->subClass == 0x02)&&(dev->protocol == 0x01))
            {
                 pnp_dev->bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_CAM;
            }
#endif
            isDeviceFound = TRUE;
            break;
        case USB_COMMUNICATION_DEVICE_CLASS:
        case USB_VENDOR_SPECIFIC_CLASS:
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)
            for (devIndex = 0; devIndex < gmaxPnpDevices; devIndex++)
            {
                if (gusbConfig[devIndex].vendor_id == dev->vendorId
                    && gusbConfig[devIndex].product_id == dev->productId)
                {
                    pnp_dev->bus.usb.usb_devtype = gusbConfig[devIndex].usb_devtype;
                    isDeviceFound = TRUE;
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"usb_devtype[%d]",pnp_dev->bus.usb.usb_devtype);
                    break;
                }
            }
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)/* if both wifi and network are enabled, and network device is not configured in usb.cfg */
            if (isDeviceFound == FALSE)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"USB network Device found which is not configured in usb.cfg");
                pnp_dev->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_NETWORK;
                isDeviceFound = TRUE;
                break;
            }
#endif  /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT */
#ifdef SHIM_USB_TUNER_SUPPORT
            if ( (TRUE == isDeviceFound) && (pnp_dev->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_TUNER ) )
            {
               int count;

               count = SHIM_GetNoOfUSBDevicePerType(pnp_dev->bus.usb.usb_devtype);

               /*If the USB device inserted is more than the required than don't post it*/
               if ( count >= SHIM_MAX_NUM_OF_USB_FRONTEND )
               {
                  isDeviceFound = FALSE;
                  USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"New USB Device found count(%d) is more than supported in the project config",count);
               }
            }
#endif /* SHIM_USB_TUNER_SUPPORT */
#else
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
            pnp_dev->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_NETWORK;
            isDeviceFound = TRUE;
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT */
#endif /* !SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT*/
            break;
        case USB_SOUND_DEVICE_CLASS:
#ifdef SHIM_PCM_HELPER_SUPPORT
            pnp_dev->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_SOUND;
            isDeviceFound =  TRUE;

#endif /*SHIM_PCM_HELPER_SUPPORT*/
        break;
case USB_HID_DEVICE_CLASS:
#ifdef SHIM_HID_DEVICE_SUPPORT
            pnp_dev->bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_HID;
            isDeviceFound = TRUE;
#endif
            break;
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
        case USB_WIRELESS_CONTROLLER_CLASS:
            if(dev->subClass == 1 && dev->protocol == 1)
            {
                pnp_dev->bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_BLUETOOTH;
                isDeviceFound = TRUE;
            }
#endif
            break;
        default:
            break;
    }

    if (isDeviceFound == FALSE)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"New USB Device found which is not configured in usb.cfg");
    }

  USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status = %d",status);
  return status;
}
#endif

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
/************************************************************************
 *    OSW_STATUS FormCoreUSBMSDEvent( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev, DeviceName deviceName)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from Storage Device Info.
 *    INPUTS       -   sdev, deviceName
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
static OSW_STATUS FormCoreUSBMSDEvent( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev, DeviceName deviceName)
{
    OSW_STATUS status = OSW_OK;
    char vendor_string[MAX_USB_VENDOR_PRODUCT_LENGTH];

    int res = 0;
    uint16_t lang_Ids[30];
    uint8_t num_lang_returned;
    int pIndex, stringLength;
    XUSBExtraDeviceInfo extraUSBDeviceInfo;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    memset(vendor_string, 0, MAX_USB_VENDOR_PRODUCT_LENGTH);

    if (sdev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Storage Device parameter is NULL");
        return OSW_NOT_OK;
    }

    if (pnp_dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PNP Device Info parameter is NULL");
        return OSW_NOT_OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Device Name - %s",sdev->device.name);

    pnp_dev->bus.usb.dev.storage.powerState = sdev->powerState;
    pnp_dev->bus.usb.dev.storage.sectorSize = sdev->sectorSize;
#ifdef ENABLE_LP64_SUPPORT
    pnp_dev->bus.usb.dev.storage.sectorCount_low= (ULONG)(sdev->sectorCount & 0xFFFFFFFF);
    pnp_dev->bus.usb.dev.storage.sectorCount_high= (ULONG)((sdev->sectorCount >> 32) & 0xFFFFFFFF);
#else
    pnp_dev->bus.usb.dev.storage.sectorCount_low= *((long *)&(sdev->sectorCount));
    pnp_dev->bus.usb.dev.storage.sectorCount_high= *((long *)&(sdev->sectorCount)+1);
#endif

    pnp_dev->bus.usb.device_name_length = sdev->device.length;
    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);

    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed",pnp_dev->bus.usb.device_name_length+1);
        status = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,sdev->device.name,pnp_dev->bus.usb.device_name_length);

        status = SHIMgetVendorAndManufacturer(sdev->device.name, vendor_string,MAX_USB_VENDOR_PRODUCT_LENGTH);

        if (status != OSW_OK)
        {
        /*    Due to some task is blocking the sys information loading SHIM is unable to find the vendor name of the USB device.
        So SHIM is not sending the device notification immediately.
        To avoid this error, extra device information from helper is used in case of sys information is failed to load.
        */

            int pIndex_j=0;
            int pIndex_i=0;
            char *loc_buffer;

            res = xusb_get_device_language_ids(&(deviceName),lang_Ids,10,&num_lang_returned);
            if (res == 0)
            {
                for(pIndex = 0; pIndex < num_lang_returned; pIndex++)
                {
                    if(lang_Ids[pIndex] == USB_LANGUAGE_ENGLISH_UK)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"English(United Kingdom) is supported");
                        res = 0;
                        break;
                    }
                    else if(lang_Ids[pIndex] == USB_LANGUAGE_ENGLISH_USA)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"English(United States) is supported");
                        res = 0;
                        break;
                    }
                    else
                    {
                        res = -1;
                    }
                }

                if (res == 0)
                {
                    res = xusb_extra_device_info_by_name(&(deviceName),lang_Ids[pIndex], &extraUSBDeviceInfo);

                    if (res == 0)
                    {
                /* copy Manufacturer name */
                        {
                            pIndex_j=0;
                            pIndex_i=0;

                            loc_buffer = malloc(sizeof(char)  *(extraUSBDeviceInfo.uManufacturer.bufStrLen/2));
                            while(pIndex_i!=(extraUSBDeviceInfo.uManufacturer.bufStrLen/2))
                            {
                                loc_buffer[pIndex_i]= extraUSBDeviceInfo.uManufacturer.buf[pIndex_j];
                                pIndex_i++;
                                pIndex_j+=2; /* 2bytes of unicode refers 1 byte of character */
                            }
                            strncpy (vendor_string, loc_buffer, (extraUSBDeviceInfo.uManufacturer.bufStrLen/2));
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EXTRA USB DEVICE uManufacturer :%d\n",extraUSBDeviceInfo.uManufacturer.bufStrLen);
                            free(loc_buffer);
                        }

                /* copy Product name */
                        {
                            status = OSW_OK;
                            pIndex_j=0;
                            pIndex_i=0;
                            loc_buffer = malloc(sizeof(char)  *(extraUSBDeviceInfo.uProduct.bufStrLen/2));
                            while(pIndex_i!=(extraUSBDeviceInfo.uProduct.bufStrLen/2))
                            {
                                loc_buffer[pIndex_i]= extraUSBDeviceInfo.uProduct.buf[pIndex_j];
                                pIndex_i++;
                                pIndex_j+=2; /* 2bytes of unicode refers 1 byte of character */
                            }

                            /* Open the file and read the model-id information. We are framing the vendor_name as "vendor [model]" */
                            strcat(vendor_string," [");
                            stringLength = strlen(vendor_string);

                            strncpy (vendor_string+stringLength, loc_buffer, (extraUSBDeviceInfo.uProduct.bufStrLen/2));
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EXTRA USB DEVICE uProduct :%d\n",extraUSBDeviceInfo.uProduct.bufStrLen);
                            free(loc_buffer);

                            if((MAX_USB_VENDOR_PRODUCT_LENGTH-strlen(vendor_string)) >= TERMINATOR_STRING_LENGTH_FOR_VERNDOR_NAME )
                            {
                                strcat(vendor_string,"]");
                            }
                        }
                    }
                    else
                    {
                        status = OSW_NOT_OK;
                    }
                }
                else
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"English Language is not supported");
                    status = OSW_NOT_OK;
                }
            }
        }

        if(status == OSW_OK)
        {
            pnp_dev->bus.usb.vendor_name_length = strlen(vendor_string);
            pnp_dev->bus.usb.vendor_name = malloc(pnp_dev->bus.usb.vendor_name_length+1);

            if(pnp_dev->bus.usb.vendor_name == NULL)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.vendor_name failed",pnp_dev->bus.usb.vendor_name_length+1);
                status = OSW_NOT_OK;
            }
            else
            {
                memset(pnp_dev->bus.usb.vendor_name,0,pnp_dev->bus.usb.vendor_name_length+1);
                memcpy(pnp_dev->bus.usb.vendor_name,vendor_string,pnp_dev->bus.usb.vendor_name_length);
            }
        }
        else
        {
            pnp_dev->bus.usb.vendor_name = NULL;
            return OSW_OK;
        }
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Exit : return value - %d",status);
    return status;
}
#endif

#if defined(SHIM_ESATA_SUPPORT) || defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
/************************************************************************
 *    void FormCoreSATAEvent_fromXStore( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from Storage Device Info.
 *    INPUTS       -   sdev
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
OSW_STATUS FormCoreSATAEvent_fromXStore( const XStoreDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev)
{
    if (sdev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Storage Device Info parameter is NULL");
        return OSW_NOT_OK;
    }

    if (pnp_dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PNP Device Info parameter is NULL");
        return OSW_NOT_OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    pnp_dev->bus_type = OSW_BUS_TYPE_SATA;

#ifdef ENABLE_LP64_SUPPORT
    pnp_dev->bus.sata_info.dev.storage.sectorCount_high = *((int *)&(sdev->sectorCount)+1);
    pnp_dev->bus.sata_info.dev.storage.sectorCount_low= *((int *)&(sdev->sectorCount));
#else
    pnp_dev->bus.sata_info.dev.storage.sectorCount_high = *((long *)&(sdev->sectorCount)+1);
    pnp_dev->bus.sata_info.dev.storage.sectorCount_low= *((long *)&(sdev->sectorCount));
#endif
    pnp_dev->bus.sata_info.dev.storage.sectorSize = sdev->sectorSize;
    pnp_dev->bus.sata_info.dev.storage.powerState = sdev->powerState;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

    return OSW_OK;
}
#endif

#ifdef SHIM_HID_DEVICE_SUPPORT
static OSW_STATUS FormCoreUSBHIDEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;



    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name - %s",devName->name);
    pnp_dev->bus.usb.device_name_length = devName->length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);
    }
     USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}
#endif/*SHIM_HID_DEVICE_SUPPORT*/

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
static OSW_STATUS FormCoreUSBBluetoothEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name - %s",devName->name);
    pnp_dev->bus.usb.device_name_length = devName->length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}
#endif/*SHIM_BLUETOOTH_DEVICE_SUPPORT*/


#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
/************************************************************************
 *    OSW_STATUS FormCoreUSBNetworkEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from Network Device Info.
 *    INPUTS       -   devName
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
static OSW_STATUS FormCoreUSBNetworkEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;

    if (devName == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device Name parameter is NULL");
        return OSW_NOT_OK;
    }

    if (pnp_dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PNP Device Info parameter is NULL");
        return OSW_NOT_OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name[%s] len[%d]",devName->name, devName->length);
    pnp_dev->bus.usb.device_name_length = devName->length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
        if(pnp_dev->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
        {
            retval = SHIMFormCoreUsbWifiEvent (devName, pnp_dev);
            if (retval != OSW_OK)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to form the wifi device information");
            }
        }
#endif
        if(pnp_dev->bus.usb.usb_devtype != OSW_USB_DEV_TYPE_WIFI)
        {
            memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
            memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);
        }
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT */

#ifdef SHIM_USB_TUNER_SUPPORT
static OSW_STATUS FormCoreUSBTunerEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;


    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name[%s] len[%d]",devName->name, devName->length);
    pnp_dev->bus.usb.device_name_length = devName->length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);
    }
     USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_PCM_HELPER_SUPPORT
static OSW_STATUS HDISHIMPcmInitialise(void)
{
    XPCMSupportedVersion version;
    OSW_STATUS status=OSW_OK;
    int res;

USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    do
    {
        res=xpcm_initialise(USB_PCM_HELPER_CLIENT_PRIORITY);

        if(res!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xpcm_initialise() failed");
            status=OSW_NOT_OK;
        break;
        }
        else
        {
             USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xpcm is initialised");
        }

/*to get the PCM helper device version*/
        res=xpcm_get_supported_versions(&version);
        if(res!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xpcm_get_supported_versions() failed");
            status=OSW_NOT_OK;
            break;
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xpcm_get_supported_versions() is successful");
        }
    /*check if PCM helper supports CAPSV1*/
        if(!(version & XPCM_VTABLE_VERSION_V2))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM helper does not support caps V1");
            status=OSW_NOT_OK;
            break;
        }

        res=xpcm_get_supported_vt(XPCM_VTABLE_VERSION_V2,&gPcmVtableV2,sizeof(gPcmVtableV2));
        if(res!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM helper does not support caps V2 %d",XPCM_VTABLE_VERSION_V2);
            status=OSW_NOT_OK;
            break;
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUPPORTED VT is got");
        }
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status = %d",status);
    return status;
 }


/************************************************************************
 *    OSW_STATUS FormCoreUSBAudioEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from Audio Device Info.
 *    INPUTS       -   devName
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
 static OSW_STATUS FormCoreUSBAudioEvent(DeviceName *devName, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;



    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name - %s",devName->name);
    pnp_dev->bus.usb.device_name_length = devName->length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,devName->name,pnp_dev->bus.usb.device_name_length);
    }
     USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}

#endif /* end of SHIM_PCM_HELPER_SUPPORT*/


#ifdef SHIM_USB_MODEM_SUPPORT
/************************************************************************
 *    OSW_STATUS FormCoreUSBSerialEvent(XSerialDeviceInfo *devName, OSW_PNP_DEV_INFO *pnp_dev)
 *    FUNCTION   - This function will frame the data structure which has to be passed to the CORE.
                     Populates the structure with the values from Network Device Info.
 *    INPUTS       -   devName
 *    OUTPUTS    -   pnp_dev
 ***********************************************************************/
static OSW_STATUS FormCoreUSBSerialEvent(const XSerialDeviceInfo *sdev, OSW_PNP_DEV_INFO *pnp_dev)
{
    OSW_STATUS retval = OSW_OK;

    if (sdev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device Name parameter is NULL");
        return OSW_NOT_OK;
    }

    if (pnp_dev == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PNP Device Info parameter is NULL");
        return OSW_NOT_OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Device Name - %s",sdev->device.name);
    pnp_dev->bus.usb.device_name_length = sdev->device.length;

    pnp_dev->bus.usb.device_name = malloc(pnp_dev->bus.usb.device_name_length+1);
    if(pnp_dev->bus.usb.device_name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc for %d bytes for pnp_dev->bus.usb.device_name failed.\n",
            pnp_dev->bus.usb.device_name_length+1);
        retval = OSW_NOT_OK;
    }
    else
    {
        memset(pnp_dev->bus.usb.device_name,0,pnp_dev->bus.usb.device_name_length+1);
        memcpy(pnp_dev->bus.usb.device_name,sdev->device.name,pnp_dev->bus.usb.device_name_length);

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usb serial device name[%s]",pnp_dev->bus.usb.device_name);
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);
    return retval;
}

static BOOLEAN SHIM_hotPlugSerialDevice(XHotplugEvent hotplug_event, char *deviceName, XSerialDeviceInfo *pSerialDeviceInfo)
{
    int res = 0;
    SHIM_DEV_INFO *pShim_dev_info;
    OSW_PNP_DEV_INFO *pnp_dev_info;
    OSW_STATUS result;
    uint32_t dev_count;

    pShim_dev_info = NULL;
    pShim_dev_info = SHIMgetDeviceFromList(deviceName);
    if(pShim_dev_info != NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB-device name is ( %s )",deviceName);
        res = xserial_get_num_devices(&dev_count);
        if(res == 0 && dev_count > 0) /* todo: if dev_count > 1 */
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No. of serial devices %d",dev_count);
            res = xserial_get_device_info_by_name((DeviceName*) &hotplug_event.device, pSerialDeviceInfo);
            if(res == 0)
            {
                if(pShim_dev_info != NULL)
                {
                    pnp_dev_info = pShim_dev_info->pnpDevInfo;

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FormCoreUSBSerialEvent ");
                    result = FormCoreUSBSerialEvent(pSerialDeviceInfo, pnp_dev_info);
                    if (result != OSW_OK)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBNetworkEvent failed");
                        freeShimDevInfo(pShim_dev_info);
                        pShim_dev_info = NULL;
                        return FALSE;
                    }

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found an serial Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",
                        pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %#x, Product ID: %#x, SerialNo: %s ",
                        pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");

                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"isUsbModeSwitched[%d] vendorId[%#x] productId[%#x] configIndex[%d]",
                                gSerialDeviceConfig.isUsbModeSwitched, pnp_dev_info->bus.usb.vendor_id, pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.configIndex);

                    if(pShim_dev_info->bIsEventPosted == FALSE)
                    {
                        pShim_dev_info->device_no = getDeviceNumber();
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before CORENotifyPnPDeviceInfo for serial modem ");
                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                        pShim_dev_info->bIsEventPosted = TRUE;
                        if(result != OSW_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                        }
                    }
                    else
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",
                                    pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                    }

                    /*TBD: writefd-post the message to UsbModemTask for processing event handling */
                }
                else
                {
                    /* got Network event without prior USB event */
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got USB-MSD Plugged event but no pShim_dev_info in the list ");

                }

            }
            else
            {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xserial_get_device_info_by_name failed! to retrieve serial device name");
            }
        }
    }

    return TRUE;
}
/* device name is in format abc/def/mno/xyz last character in this z is active interface  */
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
static USHORT SHIM_getifaceFromDeviceName(char *deviceName)
{
    USHORT temp_index = 0;
    USHORT iface = 65535;
    if(deviceName != NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"deviceName[%s] iface_str[%c]", deviceName, deviceName[14]);
        iface= deviceName[14] - '0';
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"*iface = %d", iface);
    }
    return iface;
}
#endif /*SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG*/
#endif /*SHIM_USB_MODEM_SUPPORT*/

#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
static BOOLEAN IsUSBDevicePresentInDeviceList(char *deviceName)
{
    shim_devices_t *temp;
    BOOLEAN usbDevPresent= FALSE;

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"deviceName[%s] ", deviceName);

    if(deviceInfoList)
    {
        temp = deviceInfoList;
        while(temp)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"temp->pDeviceName[%s] ", temp->pDeviceName);
            if(strncmp(deviceName, temp->pDeviceName, 11) == 0)
            {
                usbDevPresent = TRUE;
                break;
            }
            temp = temp->next;
        }
    }

    return usbDevPresent;
}
#endif/*SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG*/

/************************************************************************
 *    UBYTE getDeviceNumber()
 *    FUNCTION   - This function will return the device number that can be
                assigned to the device connected. This is done by selecting
                the least device number that's not used in the list of devices.
 *    INPUTS       -   none
 *    OUTPUTS    -   none
 ***********************************************************************/
UBYTE getDeviceNumber(void )
{
    UBYTE devNo;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Assigning the free device number*/
    devNo = f_FreeDevIndex;
    f_DeviceNumberTpl[devNo] = devNo;

    /* Finding the next free adjacent device index */
    for(;f_FreeDevIndex<=MAX_DEV_COUNT; f_FreeDevIndex++)
    {
        if(f_FreeDevIndex >= MAX_DEV_COUNT)
        {
            f_FreeDevIndex =0;
        }

        /* Device number found case*/
        if( f_DeviceNumberTpl[f_FreeDevIndex] == 0xFF)
        {
            break;
        }
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"DeviceNumber[%d] Next_FreeDevIndex[%d]",devNo,f_FreeDevIndex);
    return devNo;
}

#ifdef SHIM_PCM_HELPER_SUPPORT
static OSW_STATUS SHIMBindPcmDevice(XUSBDeviceInfo usbDevInfo,SHIM_DEV_INFO *pShim_dev_info,OSW_PNP_DEV_INFO *pnp_dev_info)
{
    int res=0;
    OSW_STATUS status=OSW_OK;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    res = xusb_bind_driver(&(usbDevInfo.device));
    if (res < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
        status = OSW_NOT_OK;
        return status;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver successful for device %s",usbDevInfo.device.name);
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found a PCM Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");

    return status;
}
#endif
/************************************************************************
 *    OSW_STATUS handle_cold_plugged_devices()
 *    FUNCTION   - This function will check if  any cold plugged devices are present in the system
 *    INPUTS       -   None
 *    OUTPUTS    -   None
 ***********************************************************************/
 static OSW_STATUS handle_cold_plugged_devices()
{
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT) || defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
     uint32_t list_index, dev_count;
    UBYTE err=OS_NO_ERR;

#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || defined(SHIM_ESATA_SUPPORT) */
    int result=OSW_NOT_OK;
#ifdef SHIM_HID_DEVICE_SUPPORT
    DeviceName hidDevice;
#endif /*SHIM_HID_DEVICE_SUPPORT*/

#ifdef SHIM_USB_HOTPLUG_SUPPORT
    uint32_t num=-1, dev_indexCount;
#endif
    OSW_STATUS status=OSW_OK;
    int res;
    XStoreDeviceInfo sdevInfo;
    XUSBDeviceInfo usbDevInfo;
    OSW_PNP_DEV_INFO *pnp_dev_info = NULL;
    SHIM_DEV_INFO *pShim_dev_info = NULL;
#ifdef SHIM_USB_HOTPLUG_SUPPORT
    BOOLEAN interestedUsbDev=FALSE;/*flag to know whether we are interested in the inserted USB device*/
#endif

    BOOLEAN BTusbDevAlreadyProceeded=FALSE;/*flag to know whether we are interested in the inserted USB device*/


#if (defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)) && !defined(SHIM_CONFIG_USB_DYNAMIC_BINDING)
    DeviceName networkDevice;
    UBYTE wifi_dev_index = 0;
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT && !SHIM_CONFIG_USB_DYNAMIC_BINDING */
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," handle_cold_plugged_devices");
    do
    {
        /* Initialize storage device info */
        sdevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        if (!sdevInfo.device.name)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);
            status = OSW_NOT_OK;
            break;
        }
        sdevInfo.device.length = NDS_MAX_DEV_LENGTH;

        /* Initialize USB device info */
        usbDevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        if (!usbDevInfo.device.name)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);
            free(sdevInfo.device.name);/*Freeing the memory allocated for STORAGE device name as we are breaking*/
            sdevInfo.device.name = NULL;
            status = OSW_NOT_OK;
            break;
        }
        usbDevInfo.device.length = NDS_MAX_DEV_LENGTH;
#ifdef SHIM_USB_HOTPLUG_SUPPORT
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_get_num_devices");

        /* Get the number of usb devices already present in the system */
        res = xusb_get_num_devices(&num);
        if(res == 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No. of USB devices found %d", num);
            for (dev_indexCount=0;dev_indexCount<num;dev_indexCount++)
            {
                interestedUsbDev=FALSE;
                pShim_dev_info = NULL;
                /* Get the device specific information */
                res = xusb_device_info_by_num(dev_indexCount, &usbDevInfo);
                if (res == 0)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device NO: %d   class %d, Device name %s, Devlength %d",dev_indexCount, usbDevInfo.class,usbDevInfo.device.name, usbDevInfo.device.length);
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
                    if ((usbDevInfo.class == USB_MSD_DEVICE_CLASS ||usbDevInfo.class == USB_WMS_DEVICE_CLASS)&&(usbDevInfo.subClass != 0x02))
                    {
                        interestedUsbDev=TRUE;
                    }
#endif
#ifdef SHIM_IGNORE_MSD /* EVOFOUTATASKY-1713: DVRLITE FD is used to enable PVR stack for USB CICAM, actually PVR functionality not required, So ignoring MSD devices */
                    if (usbDevInfo.class == USB_MSD_DEVICE_CLASS)
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Ignore MSD device");
                        interestedUsbDev = FALSE;
                    }
#endif /* SHIM_IGNORE_MSD */

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                    if (usbDevInfo.class ==USB_CAM_DEVICE_CLASS && usbDevInfo.subClass == 0x02 && usbDevInfo.protocol == 0x01)
                    {
                        interestedUsbDev=TRUE;
                    }
#endif

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
                    if (usbDevInfo.class == USB_WIRELESS_CONTROLLER_CLASS && usbDevInfo.subClass == 1 && usbDevInfo.protocol == 1)
                    {
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
                        /* In coldplug we are getting multple device notifications for same device, we need to process only first device and skip others */
                        BTusbDevAlreadyProceeded = IsUSBDevicePresentInDeviceList(usbDevInfo.device.name);
#endif
                        if(BTusbDevAlreadyProceeded == FALSE)
                        {
                            interestedUsbDev=TRUE;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device name %s is already present in SHIM device list Hence skipping it",usbDevInfo.device.name);
                        }
                    }
#endif
#ifdef SHIM_HID_DEVICE_SUPPORT
                    if (usbDevInfo.class == USB_HID_DEVICE_CLASS)
                     {
                        interestedUsbDev=TRUE;
                      }
#endif /*SHIM_HID_DEVICE_SUPPORT*/

#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)
                    if((usbDevInfo.class == USB_VENDOR_SPECIFIC_CLASS) || (usbDevInfo.class == USB_COMMUNICATION_DEVICE_CLASS))
                    {
                       interestedUsbDev=TRUE;
                    }
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT */
#ifdef SHIM_PCM_HELPER_SUPPORT
                    if(usbDevInfo.class == USB_SOUND_DEVICE_CLASS)
                    {
                        interestedUsbDev=TRUE;
                    }
#endif
                    if(interestedUsbDev==TRUE)
                    {  /*maintain list for USB-MSD or USB-Network, skip other USB devices*/
                        pShim_dev_info = malloc(sizeof(SHIM_DEV_INFO));
                        if(pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",sizeof(SHIM_DEV_INFO));
                            status = OSW_NOT_OK;
                            continue;
                        }

                        memset(pShim_dev_info,0,sizeof(SHIM_DEV_INFO));
                        pShim_dev_info->device_no = 0xFF;
                        pShim_dev_info->bIsEventPosted = FALSE;
                        pShim_dev_info->bIsValidDevice = TRUE;
                        pShim_dev_info->hotplug_ts = time(NULL);
                        pShim_dev_info->pnpDevInfo = malloc(sizeof(OSW_PNP_DEV_INFO));
                        if (pShim_dev_info->pnpDevInfo == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",sizeof(OSW_PNP_DEV_INFO));
                            status = OSW_NOT_OK;
                            continue;
                        }
                        memset(pShim_dev_info->pnpDevInfo,0,sizeof(OSW_PNP_DEV_INFO));
                        pnp_dev_info = pShim_dev_info->pnpDevInfo;

                        status = FormCoreUSBEvent(&usbDevInfo,pShim_dev_info->pnpDevInfo);
                        if (status == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBEvent failed. return value = %d",status);
                            continue;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB event formed for device name :%s with device class=%d",usbDevInfo.device.name,usbDevInfo.class);
                        }

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
                        if (SHIMisDeviceMasked(pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number))
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Above Device should be Masked as given in the usb_msd.cfg file");
                            pShim_dev_info->bIsDeviceMasked = TRUE;
                        }
#endif
                        status = SHIMaddDeviceToList(usbDevInfo.device.name, pShim_dev_info);  /* devInfo.device.name and event.name during unplug is same*/
                        if(status == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                            free(pShim_dev_info);
                            pShim_dev_info = NULL;
                            continue;
                        }

#if defined(SHIM_USB_MODEM_SUPPORT)
                        if (gSerialDeviceConfig.isUsbModeSwitched == FALSE
                            && pnp_dev_info->bus.usb.usb_devtype != OSW_USB_DEV_TYPE_MODEM)
                        {
                            SwitchMSDtoModem(pnp_dev_info->bus.usb, usbDevInfo.device);
                            if (gSerialDeviceConfig.isUsbModeSwitched == TRUE)
                            {
                                pnp_dev_info->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_MODEM;
                                pShim_dev_info->bIsEventPosted = TRUE; /* This is needed to avoid unposted count from hot plug otherwise it will post MSD device info instead modem device */
                                continue;
                            }
                        }
#endif /* SHIM_USB_MODEM_SUPPORT */
                    }

                    /* Check if the device is a mass storage device. For the value of the device class, you can check USB Specification */
                    if ((usbDevInfo.class == USB_CAM_DEVICE_CLASS) && (usbDevInfo.subClass == 0x02) && (usbDevInfo.protocol == 0x01))
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Hotplug:  USB CAM device ready to be posted !!!");

                        /* Load the device driver so that we can start using the device. */
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling to Bind the drivers for device %s",usbDevInfo.device.name);
                        res = xusb_bind_driver(&(usbDevInfo.device));
                        if (res < 0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
                            status = OSW_NOT_OK;
                            continue;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver successful for device %s",usbDevInfo.device.name);
                        }

                        pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_CAM);

                        if ((pShim_dev_info != NULL) && (pShim_dev_info->bIsEventPosted == FALSE))
                        {
                            pShim_dev_info->device_no = getDeviceNumber();
                            pnp_dev_info = pShim_dev_info->pnpDevInfo;

                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                            if(OSW_OK != result)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo CAM PNP Device failed with error %d",result);
                            }
                            else
                            {
                                pShim_dev_info->bIsEventPosted = TRUE;
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo CAM PNP Device success ");

                                status = SHIMaddDeviceToList(usbDevInfo.device.name, pShim_dev_info);  /* devInfo.device.name and event.name during unplug is same*/
                                if(status == OSW_NOT_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                    freeShimDevInfo(pShim_dev_info);
                                    pShim_dev_info = NULL;
                                    continue;
                                }
                            }
                        }
                    }
                    else if ((usbDevInfo.class == USB_MSD_DEVICE_CLASS || usbDevInfo.class == USB_WMS_DEVICE_CLASS) || (usbDevInfo.class == USB_WIRELESS_CONTROLLER_CLASS && usbDevInfo.subClass == 1 && usbDevInfo.protocol == 1 && BTusbDevAlreadyProceeded == FALSE))
                    {
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
                        /* Load the device driver so that we can start using the device. */
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling to Bind the drivers for device %s",usbDevInfo.device.name);
                        res = xusb_bind_driver(&(usbDevInfo.device));
                        if (res < 0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
                            status = OSW_NOT_OK;
                            continue;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver successful for device %s",usbDevInfo.device.name);
                        }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */
                    }
                    else if(usbDevInfo.class == USB_SOUND_DEVICE_CLASS)
                    {
#ifdef SHIM_PCM_HELPER_SUPPORT
                        res = SHIMBindPcmDevice(usbDevInfo,pShim_dev_info,pnp_dev_info);
                        if(res!=OSW_OK)
                        {
                            /*add error message here*/
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," ShimBindPcmDevice is not successful for device %s",usbDevInfo.device.name);
                            continue;
                        }
                        else
                        {
                            /*add success message here*/
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ShimBindPcmDevice  successful for device %s",usbDevInfo.device.name);
                        }
#endif
                    }
#ifdef SHIM_HID_DEVICE_SUPPORT
                    else if (usbDevInfo.class == USB_HID_DEVICE_CLASS)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling to Bind the drivers for device %s",usbDevInfo.device.name);
                        res = xusb_bind_driver(&(usbDevInfo.device));
                        if (res < 0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
                            status = OSW_NOT_OK;
                            continue;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver successful for device %s",usbDevInfo.device.name);
                        }
                        hidDevice.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
                        if (!hidDevice.name)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes.",NDS_MAX_DEV_LENGTH);
                            status = OSW_NOT_OK;
                            continue;
                        }

                        memset(hidDevice.name, 0, NDS_MAX_DEV_LENGTH);
                        pShim_dev_info = NULL;

                        pShim_dev_info =  SHIMgetDeviceFromList(usbDevInfo.device.name); /*THIS FUNCTION works with hotplug successfully*/

                        if (pShim_dev_info != NULL)
                        {
                     if(gNotifiedHIDDevicesCount==0)
                        {
                            strcpy(hidDevice.name,"/dev/input/event0");
                            hidDevice.length = strlen("/dev/input/event0");
                        }
                        else
                            {
                            strcpy(hidDevice.name,"/dev/input/event1");
                            hidDevice.length = strlen("/dev/input/event1");
                        }
                            }
                        if (pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMgetVendorSpecificDeviceFromList failed. ");
                            continue;
                            free(hidDevice.name);
                            hidDevice.name = NULL;
                        }
                        pnp_dev_info = pShim_dev_info->pnpDevInfo;
                        result = FormCoreUSBHIDEvent(&hidDevice, pnp_dev_info);/*forming usb HID event with usb device info */
                        free(hidDevice.name);
                        hidDevice.name = NULL;
                        if (status != OSW_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBHIDEvent failed. Return value = %d",status);
                            continue;
                        }

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Found a HId Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");
if(pShim_dev_info->bIsEventPosted == FALSE)
                                                {
                                                   pShim_dev_info->device_no = getDeviceNumber();
                                                     if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                                                       && (isgenie_PNP_CONNECT)
#endif
                                )
                                                          {
                                                              result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                                                                if(result != OSW_OK)
                                                                 {
                                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                                  }
                                                                else
                                                                 {
                                                                    pShim_dev_info->bIsEventPosted = TRUE;
                                                                    gNotifiedHIDDevicesCount++;
                                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo success ");
                                                                  }
                                                           } //isgenie
                                                        else
                                                        {
                                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PNP Device Info notification deferred  as Genie notified UNPLUGGED ");
                                                        }
                                                    }
                                                else
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                                }
                      }
#endif /*SHIM_HID_DEVICE_SUPPORT*/
                    else if ((usbDevInfo.class == USB_VENDOR_SPECIFIC_CLASS) || (usbDevInfo.class == USB_COMMUNICATION_DEVICE_CLASS))
                    {
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)
    /* Load the device driver so that we can start using the device. */
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling to Bind the drivers for device %s",usbDevInfo.device.name);
                        res = xusb_bind_driver(&(usbDevInfo.device));
                        if (res < 0)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
                            status = OSW_NOT_OK;
                            continue;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver successful for device %s",usbDevInfo.device.name);
                        }

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found a USB vendor specific device: Name %s.  ",usbDevInfo.device.name);

/*
SHIM_CONFIG_USB_DYNAMIC_BINDING:
if expected events are received in USB helper from USB device(network/Wifi), we can omit the Legacy helper interface.
so that once the device is binded we can receive the device details (device name, etc.,) from hot plug using OSW_PNP_Main thread
and then we can notify the events to CORE. This is not applicable for MSD.
*/
#if (defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)) && !defined(SHIM_CONFIG_USB_DYNAMIC_BINDING)
                        networkDevice.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
                        if (!networkDevice.name)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes.",NDS_MAX_DEV_LENGTH);
                            status = OSW_NOT_OK;
                            continue;
                        }

                        memset(networkDevice.name, 0, NDS_MAX_DEV_LENGTH);
                        pShim_dev_info = NULL;

#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
                        pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_NETWORK);
                        if (pShim_dev_info != NULL)
                        {
                            strcpy(networkDevice.name,"eth1");
                            networkDevice.length = strlen("eth1");
                        }
#endif
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                        if(pShim_dev_info == NULL) /* if network device is not present in the device list, check wifi device in the device list */
                        {
                            pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_WIFI);
                            if (pShim_dev_info != NULL)
                            {
                                /*
                                this is for temporarily, since we are not getting events after binding the driver so the updated device name is not received
                                This part will be removed after once this issue is fixed in USB helper.
                                */
                                strcpy(networkDevice.name,SHIM_CONFIG_USB_WIFI_INTERFACE_NAME); /* rausb0, wlan0, ce00 (celeno) */
                                networkDevice.length = strlen(SHIM_CONFIG_USB_WIFI_INTERFACE_NAME);
                            }
                        }
#endif
                        if (pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMgetVendorSpecificDeviceFromList failed. ");
                            continue;
                        }

                        /* updated the networkDevice.name into the device list.
                            this may required to remove the device from list when the device is unplugged.
                            when we detach the network device we will get unplugged events for 2 times,
                            firstly network device and then usb device..
                            during the unplugged event notification for a network device, this updated network device name will be
                            removed accordingly.
                        */
                        if (FALSE == SHIMupdateDeviceToList(networkDevice.name, pShim_dev_info))
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"updated device name(%s) is not added into the list", networkDevice.name);
                        }

                        pnp_dev_info = pShim_dev_info->pnpDevInfo;

                        status = FormCoreUSBNetworkEvent(&networkDevice, pShim_dev_info->pnpDevInfo);
                        free(networkDevice.name);
                        networkDevice.name = NULL;
                        if (status != OSW_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBNetworkEvent failed. Return value = %d",status);
                            continue;
                        }

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found a Network Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"===========================================================");

                        if(pShim_dev_info->bIsEventPosted == FALSE)
                        {
                            pShim_dev_info->device_no = getDeviceNumber();

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                            if (pnp_dev_info->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                            {
                                wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(INVALID_WIFI_DEVICE_NUMBER);
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cold-plug: SHIM_GetSlotToUpdateWifiDevInfo wifi_dev_index[%d]", wifi_dev_index);

                                if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_index)
                                {
                                    gWifi.wifi_dev_info[wifi_dev_index].device_no = pShim_dev_info->device_no;
                                    strncpy(gWifi.wifi_dev_info[wifi_dev_index].wifi_interface_name,
                                            pnp_dev_info->bus.usb.device_name, MAX_INTERFACE_NAME_LEN);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cold-plug: WiFi device is plugged!! device_type[USB-Network] device_no[%d]", gWifi.wifi_dev_info[wifi_dev_index].device_no);
                                }
                            }
                            else
#endif /*SHIM_USB_HOTPLUG_WIFI_SUPPORT*/
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cold-plug: other network device is plugged!!");
                            }

                            status = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                            pShim_dev_info->bIsEventPosted = TRUE;
                            if(status != OSW_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",status);
                                continue;
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                            }
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)\n",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                        }
#endif /*  SHIM_USB_HOTPLUG_NETWORK_SUPPORT && !SHIM_CONFIG_USB_DYNAMIC_BINDING */
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT */
                    }
                }
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_get_num_devices failed with %d",res);
            status = OSW_NOT_OK;
            break;
        }
#endif /*SHIM_USB_HOTPLUG_SUPPORT*/

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT) || defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
        /* Get the number of Storage devices (USB-MSD,eSATA,SATA) already present in the system */

        OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
            return OSW_NOT_OK;
        }

        res = SHIMStoreGetNumberOfDevices(&dev_count);
        if (res == 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No. of storage devices %d",dev_count);

#ifdef SHIM_CONFIG_PREFERRED_STORAGE_DEVICE
            int list[dev_count];
            int highprio = 0;
            int lowprio = dev_count-1;
            int dev_index;
            for(dev_index=0;dev_index<dev_count;dev_index++)
            {
                /* Get the storage device information */
                res = SHIMStoreGetDeviceInfoByIndex(dev_index,(OSW_STORAGE_DEVICE_INFO *)&sdevInfo);
                if(res == 0)
                {
                    if((sdevInfo.deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE) && (sdevInfo.features & XSTORE_DEVICE_FEATURE_REMOVABLE))
                    {
                        res = -1;

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
                        res = xusb_query_device(&(sdevInfo.device),&usbDevInfo);

                        if(res == 0)
                        {   /* USB - MSD */
                            if((gPreferredStorageDevice == USB_MSD_PREF) || (gPreferredStorageDevice == NO_PREFERRED_DEVICE))
                            {
                                list[highprio] = dev_index;
                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"detected  USB storage at :%d, setting in highprio :%d",dev_index,highprio);
                                highprio++;
                            }
                            else
                            {
                                list[lowprio] = dev_index;
                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"detected  USB storage at :%d, setting in lowprio :%d",dev_index,lowprio);
                                lowprio--;
                            }
                        }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */

#ifdef SHIM_ESATA_SUPPORT
                        if(res != 0)
                        {   /* e-sata*/
                            if((gPreferredStorageDevice == ESATA_PREF) || (gPreferredStorageDevice == NO_PREFERRED_DEVICE))
                            {
                                 list[highprio] = dev_index;
                                 USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"detected  esata storage at :%d, setting in highprio :%d",dev_index,highprio);
                                 highprio++;
                            }
                            else
                            {
                                list[lowprio] = dev_index;
                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"detected  esata  storage at :%d, setting in lowprio :%d",dev_index,lowprio);
                                lowprio--;
                            }
                        }
#endif /* SHIM_ESATA_SUPPORT */

                    }
                    else
                    {
                        list[lowprio] = dev_index;
                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"detected  other  storage at :%d, setting in lowprio :%d",dev_index,lowprio);
                        lowprio--;
                    }
                }
                else
                {
                    USB_DBG(ALL_FEATURES,LOG_ERROR, "xstore_get_device_info_by_num: Failed in get device info by num  %d",res);
                }
            }
#endif /* SHIM_CONFIG_PREFERRED_STORAGE_DEVICE */

            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"No. of storage devices %d",dev_count);

            for(list_index=0;list_index<dev_count;list_index++)
            {
                /* Get the storage device information */
#ifdef SHIM_CONFIG_PREFERRED_STORAGE_DEVICE
                res = SHIMStoreGetDeviceInfoByIndex(list[list_index],(OSW_STORAGE_DEVICE_INFO *)&sdevInfo);
#else
                res = SHIMStoreGetDeviceInfoByIndex(list_index,(OSW_STORAGE_DEVICE_INFO *)&sdevInfo);
#endif
                if(res == 0)
                {

                    if((sdevInfo.deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE) && (sdevInfo.features & (XSTORE_DEVICE_FEATURE_REMOVABLE| XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)))
                    {
                        res = -1;

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
                        res = xusb_query_device(&(sdevInfo.device),&usbDevInfo);

                        if(res == 0)
                        {   /* USB - MSD */

                            pShim_dev_info = SHIMgetDeviceFromList(usbDevInfo.device.name);
                            if(pShim_dev_info == NULL)
                                continue; /* if USB device is not added, ignore this device & continue for next device.*/

                            status = FormCoreUSBMSDEvent(&sdevInfo, pShim_dev_info->pnpDevInfo, usbDevInfo.device);
                            if (status != OSW_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBMSDEvent failed. Return value : %d",status);
                                continue;
                            }
                            pnp_dev_info = pShim_dev_info->pnpDevInfo;
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOTPLUG EVENT:: New MSD Inserted: Name %s.",sdevInfo.device.name);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor_string: %s",pnp_dev_info->bus.usb.vendor_name);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Speed = %d, powerState = %d ",pnp_dev_info->bus.usb.busSpeed,pnp_dev_info->bus.usb.dev.storage.powerState);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SectorSize = %u, SectorCount (high): %u, SectorCount (low): %u ",sdevInfo.sectorSize,pnp_dev_info->bus.usb.dev.storage.sectorCount_high,pnp_dev_info->bus.usb.dev.storage.sectorCount_low);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Total Size of the USB Disk: %lldMB \r\n",((sdevInfo.sectorCount*sdevInfo.sectorSize)/(1024 * 1024)));
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                            if (pShim_dev_info->bIsDeviceMasked)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Above Device should be Masked as given in the usb_msd.cfg file. So Not sending event to core.");
                                continue;
                            }

                            if(pShim_dev_info->bIsEventPosted == FALSE)
                            {
                                 pShim_dev_info->device_no = getDeviceNumber();

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                if(pnp_dev_info->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_MSD)
                {
                                    if(SHIMPanoramaTotalDiagInstance(PANORAMA_USB_DIAG,num_of_usb_dev)==OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaTotalDiagInstance was successful for PANORAMA USB DIAG");
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                                    }
                                    if(SHIMPanoramaUpdateParam(PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY,SHIM_USB_DEVICE_PLUGGED, (void *)pnp_dev_info)==OK)
                                    {/*2nd paramter is 1 to indicate Panorama Updation that device has been plugged*/
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUPDATE PARAM was successful ");
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                                    }
                }
#endif /* SHIM_CONFIG_PANORAMA_SUPPORT */

#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
                                if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                                {
                                    pShim_dev_info->bIsValidDevice = FALSE;
                                    pShim_dev_info->bIsEventPosted = FALSE;
                                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"No. of storage devices notification reached max :%d, so not sending the notification",gNotifiedStorageDevicesCount);
                                }
                                else
#endif
                                {
#ifdef SHIM_GENIE_TOOL_SUPPORT
                                    if (!isgenie_PNP_CONNECT)
                                    {
                                           USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Genie PNP DEVIVE is False and So Not sending event to core.");
                                                       continue;
                                           /* Don't post the event until genie notify PNP Device PLUG in */
                                    }
#endif
                                    status = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                                    pShim_dev_info->bIsEventPosted = TRUE;
                                    if(status != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",status);
                                    }
                                    else
                                    {
                                        gNotifiedStorageDevicesCount++;
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success, total notified storage devices :%d \n",gNotifiedStorageDevicesCount);
                                    }
                                }
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)\n",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                            }

                        }
#endif/*SHIM_USB_HOTPLUG_MSD_SUPPORT*/
#if defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
                        if (res != 0)
                        {   /* eSATA Device */

                            pShim_dev_info = malloc(sizeof(SHIM_DEV_INFO));
                            if(pShim_dev_info == NULL)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Detected cold  Plugged eSATA device but malloc for pShim_dev_info (device list) failed. So ignoring the event ");
                                status = OSW_NOT_OK;
                                continue;
                            }
                            memset(pShim_dev_info,0,sizeof(SHIM_DEV_INFO));
                            pShim_dev_info->device_no = 0xFF;
                            pShim_dev_info->bIsEventPosted = TRUE;
                            pShim_dev_info->bIsValidDevice = TRUE;
                            /* This does not play any significance for eSATA devices */
                            pShim_dev_info->hotplug_ts = time(NULL);
                            pShim_dev_info->pnpDevInfo = malloc(sizeof(OSW_PNP_DEV_INFO));
                            if (pShim_dev_info->pnpDevInfo == NULL)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed for pnpDevInfo");
                                status = OSW_NOT_OK;

                                break;
                            }
                            memset(pShim_dev_info->pnpDevInfo,0,sizeof(OSW_PNP_DEV_INFO));
                            pnp_dev_info = pShim_dev_info->pnpDevInfo;
                            status = FormCoreSATAEvent_fromXStore(&sdevInfo, pShim_dev_info->pnpDevInfo);
                            if (status == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreSATAEvent_fromXStore failed.");
                                break;
                            }

                            status = SHIMaddDeviceToList(sdevInfo.device.name, pShim_dev_info);
                            if(status == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                freeShimDevInfo(pShim_dev_info);
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Detected cold  Plugged eSATA device but SHIMaddDeviceToList (device list) failed. So ignoring the event ");
                                continue;
                            }

                            status = ata_identify(&(sdevInfo.device),&(pShim_dev_info->pnpDevInfo->bus.sata_info));
                            if(status == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ata_identify failed.");
                                continue;
                            }
                            else
                            {
                                if(sdevInfo.features & XSTORE_DEVICE_FEATURE_REMOVABLE)
                                {
                                    pShim_dev_info->pnpDevInfo->bus.sata_info.features = DEVICE_IS_REMOVABLE;
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"handle_cold_plugged_devices - eSATA device is removable");
                                }

                                pShim_dev_info->device_no = getDeviceNumber();
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"pShim_dev_info->device_no = %d\npShim_dev_info->bIsDeviceMasked = %d\npShim_dev_info->bIsEventPosted=%d\npShim_dev_info->pnpDevInfo->bus_type=%d ",
                                    pShim_dev_info->device_no,
                                    pShim_dev_info->bIsDeviceMasked,
                                    pShim_dev_info->bIsEventPosted,
                                    pShim_dev_info->pnpDevInfo->bus_type);
#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT
                                if(sdevInfo.features & XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)
                                {
                                    pShim_dev_info->pnpDevInfo->bus.sata_info.features = XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH;

                                    if(SHIMPanoramaTotalDiagInstance(PANORAMA_HDD_DIAG,1)==OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaTotalDiagInstance was successfull");
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                                    }
                                    if(SHIMPanoramaUpdateParam(COREDIAG_API_PARAM_I_HDD_i_TEMPERATURE,num_of_hdd,(void *) pnp_dev_info)==OK)
                                    {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successfull");
                                    }
                                    else
                                    {
                                      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed");
                                    }
                                    num_of_hdd++;
                                    pShim_dev_info->bIsEventPosted = FALSE;
                                    pShim_dev_info->bIsValidDevice = FALSE;

                                }
#endif
#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
                                if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                                {
                                    pShim_dev_info->bIsEventPosted = FALSE;
                                    pShim_dev_info->bIsValidDevice = FALSE;
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No. of storage devices notification reached max :%d, so not sending the notification",gNotifiedStorageDevicesCount);
                                }
                                else
#endif
                                {
#if defined( SHIM_ESATA_SUPPORT )||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)

#ifdef SHIM_GENIE_TOOL_SUPPORT
                                    if (!isgenie_PNP_CONNECT)
                                    {
                                           USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Genie PNP DEVIVE is False and So Not sending event to core.");
                                                       continue;
                                              /* Don't post the event until genie notify PNP Device PLUG in */
                                    }
#endif
                                    status = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                                    if(status != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",status);
                                    }
                                    else
                                    {
                                        gNotifiedStorageDevicesCount++;
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo notifying esata success, total notified storage devices :%d \n ",gNotifiedStorageDevicesCount);
                                    }
#endif
                                }
                            }

                        } /* eSATA Device */
#endif/* SHIM_ESATA_SUPPORT */
                    }   /*  sdevInfo.deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE && sdevInfo.features & XSTORE_DEVICE_FEATURE_REMOVABLE */
                }   /* xstore_get_device_info_by_num res == 0 */
                else
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_device_info_by_num failed with %d",res);
                    status = OSW_NOT_OK;
                }
            }   /* for loop */

        }   /* xstore_get_num_devices res == 0 */
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_num_devices failed with %d",res);
            OSSemPost(partition_sem);
            status = OSW_NOT_OK;
            break;
        }

        OSSemPost(partition_sem);
#endif

        if(SHIMgetUnPostedDeviceCount() > 0
#ifdef SHIM_GENIE_TOOL_SUPPORT
           && isgenie_PNP_CONNECT
#endif
          )
            timeout = USB_STORAGE_EVENT_TIMEOUT;
        else
            timeout = POLL_INDEFINITE_TIMEOUT;
    }while(0);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," return value - %d",status);
    return status;
}
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
/************************************************************************
 *    void OSW_pnp_main()
 *    FUNCTION   -  This is the main task which polls for the events from the helper libraries and posts them to CORE
 *    INPUTS       -   None
 *    OUTPUTS    -   name
 ***********************************************************************/
static void OSW_pnp_main(void *data)
{
    int event_fd = 0, res = 0, rval,count;
    uint32_t  totalSizeOfPollFds;
    uint32_t  numberOfUsbDevices;
    XHotplugEvent hotplug_event;
    char devName[NDS_MAX_DEV_LENGTH];
    OSW_STATUS result;
    XUSBDeviceInfo usbDevInfo = { 0 };
    uint32_t dev_indexCount = 0;
    BOOLEAN CAMusbDevAlreadyProceeded = FALSE;  /*flag to know whether we are interested in the inserted USB device*/
#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    SHIMDeviceName deviceName;
    UBYTE err=OS_NO_ERR;
#endif

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
    XStoreDeviceInfo sdevInfo;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || SHIM_ESATA_SUPPORT */

    SHIM_DEV_INFO *pShim_dev_info = NULL;
    SHIM_DEV_INFO *tempShim_dev_info = NULL;

    OSW_PNP_DEV_INFO *pnp_dev_info = NULL;
    BOOLEAN interestedUsbDev=FALSE;/*flag to know whether we are interested in the inserted USB device*/
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
    uint32_t dev_count;
#endif

#ifdef SHIM_CONFIG_WIFI_SUPPORT
    XWifiEvent wifi_event;
    UBYTE wifi_dev_index = INVALID_WIFI_DEVICE_INDEX;
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)
    XSerialDeviceInfo serialDeviceInfo;
    int dev_index;
#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
    int iface = 0;
#endif
#endif /* SHIM_USB_MODEM_SUPPORT*/

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"%p total Fds[%d]", data, gtotalPnpDevicesForEvents);

    /*Initialide the device number table */
    memset(f_DeviceNumberTpl,0xFF,sizeof(f_DeviceNumberTpl));

#ifndef SHIM_CONFIG_USB_DYNAMIC_BINDING
    /* Check if there is already a USB device connected to the system */
       /* TODO: Handle the device list event for cold-plugged devices */
    result = handle_cold_plugged_devices();
    if(result != OSW_OK)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"handle_cold_plugged_devices failed, returned %d",result);
        /* Check in which cases this can fail. TODO */
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"handle_cold_plugged_devices is successful");
    }
#endif /* SHIM_CONFIG_USB_DYNAMIC_BINDING */

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
    /* Initialize storage device info */
    sdevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
    if (!sdevInfo.device.name)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);/*proceeding further without breaking the flow as this scenario will be handled in CORE*/
    }
    sdevInfo.device.length = NDS_MAX_DEV_LENGTH;
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || SHIM_ESATA_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)
    /* Initialize storage device info */
    serialDeviceInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
    if (!serialDeviceInfo.device.name)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);/*proceeding further without breaking the flow as this scenario will be handled in CORE*/
    }
    serialDeviceInfo.device.length = NDS_MAX_DEV_LENGTH;

#ifdef SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG
    gSerialDeviceConfig.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
    if (!gSerialDeviceConfig.device.name)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);/*proceeding further without breaking the flow as this scenario will be handled in CORE*/
    }
    gSerialDeviceConfig.device.length = NDS_MAX_DEV_LENGTH;
#endif
#endif /* SHIM_USB_MODEM_SUPPORT*/

    /* Initialize USB device info */
    usbDevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
    if (!usbDevInfo.device.name)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);/*proceeding further without breaking the flow as this scenario will be handled in CORE*/
    }
    usbDevInfo.device.length = NDS_MAX_DEV_LENGTH;
    /* Create the event queue, using this queue the client will be notified about the hotplug/un-plug events */
    event_fd = xhotplug_open_event_queue();

    if (event_fd < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open hotplug event queue, errno:%d(%s) ", errno, strerror(errno));
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HotPlug device opened!hotplug-fd[%d] ", event_fd);
    }

    /* Subscribe for the interested events from the helper library */
    res = xhotplug_subscribe_events(event_fd, XHOTPLUG_EVENT_DEVICE_PLUGGED | XHOTPLUG_EVENT_DEVICE_UNPLUGGED);
    if(res < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"'xhotplug_subscribe_events' Failed");
    }

    totalSizeOfPollFds = 0;
    gpollfds[totalSizeOfPollFds].fd = event_fd;
    gpollfds[totalSizeOfPollFds].events = POLLIN;
    gpollfds[totalSizeOfPollFds].revents = 0;
    ++totalSizeOfPollFds;

#ifdef SHIM_CONFIG_WIFI_SUPPORT
    if (event_fd >= 0 && res >= 0)
    {
        res = SHIM_OpenWiFiDevice();

        if (res != 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"WiFi device not opened!res[%d]", res );
        }
        else
        {
            /* setup poll structure to monitor POLLIN events */
            gpollfds[totalSizeOfPollFds].fd = gWifi.fd;
            gpollfds[totalSizeOfPollFds].events = POLLIN;
            gpollfds[totalSizeOfPollFds].revents = 0;
            ++totalSizeOfPollFds;
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi device opened! fd[%d]", gWifi.fd);
#ifndef SHIM_USB_HOTPLUG_WIFI_SUPPORT
        res=OSW_wifi_notify();
#endif
        }
    }
    else
    {
          USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"some problem in hotPlug device!! fd[%d] res[%d]", event_fd, res);
    }

#endif

#ifdef SHIM_CONFIG_USB_DYNAMIC_BINDING
    /* Check if there is already a USB device connected to the system */
       /* TODO: Handle the device list event for cold-plugged devices */
    result = handle_cold_plugged_devices();
    if(result != OSW_OK)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"handle_cold_plugged_devices failed, returned %d",res);
        /* Check in which cases this can fail. TODO */
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"handle_cold_plugged_devices is successful");
    }
#endif /* SHIM_CONFIG_USB_DYNAMIC_BINDING */

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    gpollfds[totalSizeOfPollFds].fd      = f_PNPFifoReadFd;
    gpollfds[totalSizeOfPollFds].events  = POLLIN;
    gpollfds[totalSizeOfPollFds].revents     = 0;
    ++totalSizeOfPollFds;
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
    while (1)
    {
        if(SHIMgetUnPostedDeviceCount() > 0
#ifdef SHIM_GENIE_TOOL_SUPPORT
           && isgenie_PNP_CONNECT
#endif
           )
            timeout = USB_STORAGE_EVENT_TIMEOUT;
        else
            timeout = POLL_INDEFINITE_TIMEOUT;

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[%d]polling for hotplug/hotunplug events ... with timeout = %d",OSTimeGet(),timeout);

        rval=poll(gpollfds, totalSizeOfPollFds, timeout);

        if (rval <0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"'POLL returned error. errno = %d",errno);
            continue;
        }
        else if(rval == 0 )
        { /* If poll timeout, check if we have to send a pending event to core */
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"poll timedout");
#ifdef SHIM_GENIE_TOOL_SUPPORT
            if (!isgenie_PNP_CONNECT)
            {
                /* Don't post the event until Genie notifies PNP Plug In*/
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," UnPosted Device Info notification deferred ");
                continue;
            }
#endif

            while(1)
            {
                pShim_dev_info = SHIMgetUnPostedDeviceInfo();
                if(pShim_dev_info == NULL)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMgetUnPostedDeviceInfo returned NULL");
                    break;
                }
                else
                {
                    pnp_dev_info = pShim_dev_info->pnpDevInfo;
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usb_devtype[%d] Vendor ID: %#x, Product ID: %#x, SerialNo: %s\n ",pnp_dev_info->bus.usb.usb_devtype, pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %#x, deviceSubClass = %#x, protocol = %#x\n",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Speed = %d ",pnp_dev_info->bus.usb.busSpeed);
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                    pShim_dev_info->device_no = getDeviceNumber();

#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
                    if ((pnp_dev_info->bus.usb.device_class == USB_MSD_DEVICE_CLASS) || \
                        (pnp_dev_info->bus.usb.device_class == USB_WMS_DEVICE_CLASS && pnp_dev_info->bus.usb.sub_class != 0x02 && pnp_dev_info->bus.usb.protocol != 0x01))
                    {
                        if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                        {
                            pShim_dev_info->bIsValidDevice = FALSE;
                            pShim_dev_info->bIsEventPosted = FALSE;
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"Not notifying the as count has reached the max value :%d",gMaxStorageDevices);
                        }
                    }

                    if(gNotifiedStorageDevicesCount < gMaxStorageDevices)
#endif
                    {
                        if(isgenie==FALSE)
                        {
                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                        }
                        if(result != OSW_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            if ((pnp_dev_info->bus.usb.device_class == USB_MSD_DEVICE_CLASS) || \
                                (pnp_dev_info->bus.usb.device_class == USB_WMS_DEVICE_CLASS && pnp_dev_info->bus.usb.sub_class != 0x02 && pnp_dev_info->bus.usb.protocol != 0x01) )
                            {
                                ++gNotifiedStorageDevicesCount;
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"gNotifiedStorageDevicesCount %d", gNotifiedStorageDevicesCount);
                            }
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success. USB info posted to core.");
                        }
                        pShim_dev_info->bIsEventPosted = TRUE;
                    }
                }
            }
            continue;
        }

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
       if ( ( gpollfds[totalSizeOfPollFds-1].revents == POLLIN ) && ( gpollfds[totalSizeOfPollFds-1].fd == f_PNPFifoReadFd ) )
       {
            HDI_STATUS HDIStatus = OK;
            char acPNP_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = { 0 };
            shim_devices_t *Head= NULL, *Current=NULL;
            pthread_t tabledID = -1;
            HDIStatus = SHIM_OSW_PNP_ReadFifo(acPNP_Fifo_buf);
            if( OK != HDIStatus )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PNP Read info fail");
            }
            if( 0 == strcmp(acPNP_Fifo_buf, SHIM_POLL_SUSPEND) )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PNP POLL SHUTDOWN");
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
                if ( NULL != sdevInfo.device.name )
                {
                    free(sdevInfo.device.name);
                }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || SHIM_ESATA_SUPPORT */
#if defined(SHIM_USB_MODEM_SUPPORT)
                if( NULL != serialDeviceInfo.device.name )
                {
                    free(serialDeviceInfo.device.name);
                }
#endif /* SHIM_USB_MODEM_SUPPORT*/
                if( NULL != usbDevInfo.device.name )
                {
                    free(usbDevInfo.device.name);
                }

#ifdef SHIM_USB_MODEM_SUPPORT
                if ( NULL != tmpDeviceInfo.device.name)
                {
                    free(tmpDeviceInfo.device.name);
                    tmpDeviceInfo.device.name = NULL;
                }
#endif /* SHIM_USB_MODEM_SUPPORT */
                Head = deviceInfoList;
                while(Head)
                {
                    Current = Head;
                    Head = Head->next;
                    freeShimDevInfo(Current->devInfo);
                    free(Current->pDeviceName);
                    free(Current);
                }
                deviceInfoList = NULL;
                gtotalPnpDevicesForEvents =0;
                gNotifiedStorageDevicesCount = 0;
                timeout = POLL_INDEFINITE_TIMEOUT;
                xhotplug_close_event_queue(event_fd);
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
                OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#ifdef UCOS_INTERFACE_EXTENSION
                tabledID = OSThreadSelf();
                OSThreadExit( tabledID, (void* )&value_ptr_pnp);
#else
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_pnp_main table ID not cleared need to enable UCOS_INTERFACE_EXTENSION");
#endif /* UCOS_INTERFACE_EXTENSION */
                break;
            }
       }
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        if (gpollfds[0].revents == POLLIN && gpollfds[0].fd == event_fd) /* events for hot-plug device */
        {
            hotplug_event.device.name = devName;
            hotplug_event.device.length = NDS_MAX_DEV_LENGTH;
            res = xhotplug_get_event(event_fd,&hotplug_event);
            if (res < 0)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xhotplug_get_event returned error: %d",res);
                continue;
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[%d]Got event from the HOTPLUG helper: device:0x%x ,event:0x%x, name:%s, length=%d",
                                    OSTimeGet(),
                                    hotplug_event.device_type,
                                    hotplug_event.event,
                                    hotplug_event.device.name,
                                    hotplug_event.device.length);

                if (hotplug_event.event == XHOTPLUG_EVENT_DEVICE_PLUGGED)
                {
                    interestedUsbDev=FALSE;

                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[%d]Got device PLUGGED Event deviceType[%d]",OSTimeGet(), hotplug_event.device_type);

                    if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_USB)
                    {
#ifdef SHIM_USB_HOTPLUG_SUPPORT
                        count=0;
                        numberOfUsbDevices=0;
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got PLUGGED USB Event. usb dev name ( %s ).",hotplug_event.device.name);

                        do
                        {
                            /* For some USB Devices, the initialization time is somewhat more than the normal time.
                            * Because of this, when we query the usb helper it is returning errors for some ioctl calls
                            * and returning the number of usb devices as zero. Hence adding this delay and retry */
                            sleep(1);
                            res=xusb_get_num_devices(&numberOfUsbDevices);
                            if (res < 0)
                            {
                               USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_get_num_devices failed! result:%d",res);
                            }
                            count++;
                        }while ((numberOfUsbDevices == 0) && (count < MAX_USB_DEVICES_SUPPORTED));

                        if (res == 0)   /* Got the number of usb devices from the helper */
                        {
#if !defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
                            pShim_dev_info = NULL;
#endif

                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of USB devices found %d",numberOfUsbDevices);

                            res = xusb_device_info_by_name(&(hotplug_event.device), &usbDevInfo);
                            if (res == 0)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB dev class = %d USB dev name ( %s ) from USB helper API.",
                                    usbDevInfo.class,usbDevInfo.device.name);

#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
                                /* USB_MSD_DEVICE_CLASS - Mass Storage device, also applicable for USB modem/serial device till switching to serial */
                                if (((usbDevInfo.class == USB_MSD_DEVICE_CLASS) || (usbDevInfo.class == USB_WMS_DEVICE_CLASS && usbDevInfo.protocol != 0x01)) \
                                  && (usbDevInfo.subClass != 0x02))
                                {
                                    interestedUsbDev=TRUE;
                                }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#ifdef SHIM_IGNORE_MSD /* EVOFOUTATASKY-1713: DVRLITE FD is used to enable PVR stack for USB CICAM, actually PVR functionality not required, So ignoring MSD devices */
                                if (usbDevInfo.class == USB_MSD_DEVICE_CLASS)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Ignore MSD device");
                                    interestedUsbDev = FALSE;
                                }
#endif /* SHIM_IGNORE_MSD */
/*SHIM_USBCAM_DEVICE_SUPPORT and USB_DVBCI_CAM_CONTROLLER_CLASS names will be changed later*/
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                                if ((usbDevInfo.class == USB_CAM_DEVICE_CLASS) && (usbDevInfo.subClass == 0x02) && (usbDevInfo.protocol == 0x01))
                                {
                                    interestedUsbDev=TRUE;
                                }
#endif

#ifdef SHIM_HID_DEVICE_SUPPORT
 if (usbDevInfo.class == USB_HID_DEVICE_CLASS)
                                {
                                    interestedUsbDev=TRUE;
                                }
 #endif /*SHIM_HID_DEVICE_SUPPORT*/
#ifdef SHIM_PCM_HELPER_SUPPORT
                                if(usbDevInfo.class == USB_SOUND_DEVICE_CLASS)
                                {
                                    interestedUsbDev=TRUE;
                                }
#endif
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
                                if (usbDevInfo.class == USB_WIRELESS_CONTROLLER_CLASS && usbDevInfo.subClass == 1 && usbDevInfo.protocol == 1)
                                {
                                    interestedUsbDev=TRUE;
                                }
#endif

#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)
                                /* USB_VENDOR_SPECIFIC_CLASS - applicable for USB-Network, USB-Wifi, USB-modem devices */
                                if((usbDevInfo.class == USB_VENDOR_SPECIFIC_CLASS) || (usbDevInfo.class == USB_COMMUNICATION_DEVICE_CLASS))
                                {
                                    interestedUsbDev=TRUE;
                                }
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT */

                                if(interestedUsbDev==TRUE)
                                {
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) && defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                                    if(gSerialDeviceConfig.isUsbModeSwitched == TRUE)
                                    {
                                        iface = SHIM_getifaceFromDeviceName(hotplug_event.device.name);
                                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG," vendorId[%#x] productId[%#x] iface[%d]",
                                            gSerialDeviceConfig.vendorId, gSerialDeviceConfig.productId,iface);
                                        for (dev_index=0; dev_index<MAX_USB_MODEM_DEVICE_CONFIG; dev_index++)
                                        {
                                            if ((gSerialDeviceConfig.vendorId == usb_modem_config[dev_index].vendor_id)
                                                    && (gSerialDeviceConfig.productId == usb_modem_config[dev_index].product_id)
                                                    && (iface == usb_modem_config[dev_index].modem_config_data.active_interface))
                                            {
                                                gSerialDeviceConfig.device.length = usbDevInfo.device.length;
                                                memset(gSerialDeviceConfig.device.name,0,usbDevInfo.device.length+1);
                                                memcpy(gSerialDeviceConfig.device.name, usbDevInfo.device.name, usbDevInfo.device.length);
                                                break;
                                            }
                                        }

                                        if(dev_index == MAX_USB_MODEM_DEVICE_CONFIG)
                                        {
                                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"couldnt find event with vendorId[%#x] productId[%#x] iface[%d]",
                                                gSerialDeviceConfig.vendorId, gSerialDeviceConfig.productId,iface,iface);
                                            continue;
                                        }
                                    }
#endif
                                    /*maintain list for USB-MSD or USB-Network, skip other USB devices*/
                                    pShim_dev_info = malloc(sizeof(SHIM_DEV_INFO));

                                    if(pShim_dev_info == NULL)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",sizeof(SHIM_DEV_INFO));
                                        continue;
                                    }

                                    memset(pShim_dev_info,0,sizeof(SHIM_DEV_INFO));
                                    pShim_dev_info->bIsEventPosted = FALSE;
                                    pShim_dev_info->bIsValidDevice = TRUE;
                                    pShim_dev_info->device_no = 0xFF;
                                    pShim_dev_info->hotplug_ts = time(NULL);
                                    pShim_dev_info->pnpDevInfo = malloc(sizeof(OSW_PNP_DEV_INFO));
                                    memset(pShim_dev_info->pnpDevInfo,0,sizeof(OSW_PNP_DEV_INFO));

                                    result = FormCoreUSBEvent(&usbDevInfo,pShim_dev_info->pnpDevInfo);
                                    if (result != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBEvent failed ");
                                        freeShimDevInfo(pShim_dev_info);
                                        continue;
                                    }

                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;

#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
                                    if (SHIMisDeviceMasked(pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number))
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Above Device should be Masked as given in the usb_msd.cfg file");
                                        pShim_dev_info->bIsDeviceMasked = TRUE;
                                    }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT */

                                    result = SHIMaddDeviceToList(hotplug_event.device.name, pShim_dev_info);
                                    if(result != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                        freeShimDevInfo(pShim_dev_info);
                                        continue;
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"added hotplug_event dev ( %s ) to dev list",hotplug_event.device.name);
                                    }

#if defined(SHIM_USB_MODEM_SUPPORT)
                                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB product_id:%#x, vendorId:%#x",
                                                    pnp_dev_info->bus.usb.product_id, pnp_dev_info->bus.usb.vendor_id);

                                    if (gSerialDeviceConfig.isUsbModeSwitched == FALSE) /* todo: need to check more condition to avoid for other usb devices */
                                    {
                                        SwitchMSDtoModem(pnp_dev_info->bus.usb, hotplug_event.device);

                                        if (gSerialDeviceConfig.isUsbModeSwitched == TRUE )
                                        {
                                            pShim_dev_info->device_no = getDeviceNumber();
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Switched MSDtoModem : USB product_id:%#x, vendorId:%#x",
                                                            pnp_dev_info->bus.usb.product_id, pnp_dev_info->bus.usb.vendor_id);

                                            SHIMremoveDeviceFromList(hotplug_event.device.name);

                                            continue;
                                        }
                                    }
                                    else
                                    {
                                       USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB product_id:%#x, vendorId:%#x",
                                                            pnp_dev_info->bus.usb.product_id, pnp_dev_info->bus.usb.vendor_id);

                                        /* product id should be different once it is switched from USB MSD to modem device */
                                        if (gSerialDeviceConfig.isUsbModeSwitched == TRUE
                                            && pnp_dev_info->bus.usb.vendor_id == gSerialDeviceConfig.vendorId
                                            && pnp_dev_info->bus.usb.product_id != gSerialDeviceConfig.productId)
                                        {
                                            for (dev_index=0; dev_index<MAX_USB_MODEM_DEVICE_CONFIG; dev_index++)
                                            {
                                                if (gSerialDeviceConfig.vendorId == usb_modem_config[dev_index].vendor_id
                                                    && gSerialDeviceConfig.productId == usb_modem_config[dev_index].product_id )
                                                {
                                                    /* Product Id is not changed since CORE needs modified product id */
                                                    pnp_dev_info->bus.usb.vendor_id = usb_modem_config[dev_index].vendor_id;
                                                    pnp_dev_info->bus.usb.device_class  = usb_modem_config[dev_index].device_class;
                                                    pnp_dev_info->bus.usb.sub_class  = usb_modem_config[dev_index].sub_class;
                                                    pnp_dev_info->bus.usb.protocol  = usb_modem_config[dev_index].protocol;
                                                    pnp_dev_info->bus.usb.configIndex  = usb_modem_config[dev_index].configIndex;
                                                    pnp_dev_info->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_MODEM;

                                                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"received Plugged event for USB-modem!! vendorId[%#x] productId[%#x] configIndex[%d]",
                                                    pnp_dev_info->bus.usb.vendor_id, pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.configIndex);

                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB switched from  - MSD to Modem");

                                                    break;
                                                }
                                            }
#if !defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
                                            /* reset the flag, so that allow xusb_bind_driver and check the device type XHOTPLUG_DEVICE_TYPE_SERIAL */
                                            gSerialDeviceConfig.isUsbModeSwitched = FALSE;
#endif
                                        }
                                        else if (gSerialDeviceConfig.isUsbModeSwitched == TRUE)
                                        {
                                            /* USB may be switched to modem while cold plug..waiting for usb SERIAL device type  */
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isUsbModeSwitched[%d] USB switched to modem! vendorId[%#x] productId[%#x] configIndex[%d]",
                                                gSerialDeviceConfig.isUsbModeSwitched, pnp_dev_info->bus.usb.vendor_id, pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.configIndex);
                                        }
                                    }
#if !defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
                                   if (gSerialDeviceConfig.isUsbModeSwitched == FALSE)
#endif
#endif /* SHIM_USB_MODEM_SUPPORT */
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling xusb_bind_driver ");
                                        res = xusb_bind_driver(&usbDevInfo.device);
                                        if (res < 0)
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_bind_driver failed with %d",res);
                                        }
                                        else
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xusb_bind_driver success");
                                        }
                                    }
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"interestedUsbDev USB not found ");
                                }
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_device_info_by_name failed with %d",res);
                            }
                        }
#else
                        USB_DBG(ALL_FEATURES,LOG_ERROR,"USB Device type notification is not expected");
#endif /* SHIM_USB_HOTPLUG_SUPPORT */
                    }
                    else
                    {
                        switch (hotplug_event.device_type)
                        {
                            case XHOTPLUG_DEVICE_TYPE_SOUND:
                            {
#ifdef SHIM_PCM_HELPER_SUPPORT
                                pShim_dev_info = SHIMgetAudioDeviceFromList(hotplug_event.device.name);

                                if(pShim_dev_info != NULL)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for XHOTPLUG_DEVICE_TYPE_SOUND. ");
                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;
                                    result = FormCoreUSBAudioEvent(&(hotplug_event.device), pnp_dev_info);
                                    if (result == OSW_NOT_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBAudioEvent failed");
                                        freeShimDevInfo(pShim_dev_info);
                                    }

                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found an Audio Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
                                    /*calling function to open and configure PCM Device*/
                                    res = SHIMPcmDeviceOpen(pShim_dev_info->device_no);
                                    if(res!=OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," SHIMPcmDeviceOpen failed");
                                        break;
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPcmDeviceOpen success");
                                    }
                                    if(pShim_dev_info->bIsEventPosted == FALSE)
                                    {
                                        pShim_dev_info->device_no = getDeviceNumber();
                                        if(isgenie==FALSE)
                                        {
                                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                                            pShim_dev_info->bIsEventPosted = TRUE;
                                            if(result != OSW_OK)
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                            }
                                            else
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                            }
                                        } //isgenie
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                    }
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got SOUND event but no pShim_dev_info in the list ");
                                }

 #endif

                            }
                            break;
                            case XHOTPLUG_DEVICE_TYPE_STORAGE:
                            {
                                res = -1;
#ifdef  SHIM_USB_HOTPLUG_MSD_SUPPORT

                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for storage device. device name ( %s )",hotplug_event.device.name);
                                res = xusb_query_device(&(hotplug_event.device),&usbDevInfo);
                                if(res == 0)
                                { /* api success which means its an USB-MSD */
#ifdef SHIM_USB_HOTPLUG_MSD_SUPPORT
                                    pShim_dev_info = NULL;

                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB-MSD device name is ( %s )",usbDevInfo.device.name);
                                    pShim_dev_info = SHIMgetDeviceFromList(usbDevInfo.device.name);
                                    if(pShim_dev_info != NULL)
                                    {

                                        OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);

                                        if(err!=OS_NO_ERR)
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
                                            return;
                                        }

                                        res = SHIMStoreGetNumberOfDevices(&dev_count);
                                        OSSemPost(partition_sem);

                                        if(res == 0)
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No. of storage devices %d",dev_count);
                                            deviceName.name =hotplug_event.device.name;
                                            deviceName.length = hotplug_event.device.length;
                                            res = OSW_StoreGetDeviceInfoByName(deviceName, (OSW_STORAGE_DEVICE_INFO *)&sdevInfo);
                                            if(res == 0)
                                            {
                                                pnp_dev_info = pShim_dev_info->pnpDevInfo;/*copying the usb device info */
                                                result = FormCoreUSBMSDEvent(&sdevInfo,pnp_dev_info,usbDevInfo.device);/*forming usb msd event with usb device info and storage info*/

                                                if(result != OSW_OK)
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBMSDEvent failed ");
                                                    continue;
                                                }

                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOTPLUG EVENT:: New MSD Inserted: Name %s.",sdevInfo.device.name);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor_string: %s",pnp_dev_info->bus.usb.vendor_name);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Speed = %d, powerState = %d ",pnp_dev_info->bus.usb.busSpeed,pnp_dev_info->bus.usb.dev.storage.powerState);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SectorSize = %u, SectorCount (high): %u, SectorCount (low): %u ",sdevInfo.sectorSize,pnp_dev_info->bus.usb.dev.storage.sectorCount_high,pnp_dev_info->bus.usb.dev.storage.sectorCount_low);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Total Size of the USB Disk: %lldMB \r\n",((sdevInfo.sectorCount*sdevInfo.sectorSize)/(1024 * 1024)));
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                                                if (pShim_dev_info->bIsDeviceMasked)
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Above Device should be Masked as given in the usb_msd.cfg file. So Not sending event to core.");
                                                    continue;
                                                }

                                                if(pShim_dev_info->bIsEventPosted == FALSE)
                                                {
                                                    pShim_dev_info->device_no = getDeviceNumber();

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                                                    if(SHIMPanoramaTotalDiagInstance(PANORAMA_USB_DIAG,num_of_usb_dev)==OK)
                                                    {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaTotalDiagInstance was successful for PANORAMA USB DIAG");
                                                    }
                                                    else
                                                    {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                                                    }
                                                    if(SHIMPanoramaUpdateParam(PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY,SHIM_USB_DEVICE_PLUGGED, (void *)pnp_dev_info)==OK)
                                                    {/*2nd paramter is 1 to indicate Panorama Updation that device has been plugged*/
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUPDATE PARAM was successful ");
                                                    }
                                                    else
                                                    {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                                                    }
#endif /* SHIM_CONFIG_PANORAMA_SUPPORT */
#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
                                                    if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                                                    {
                                                        pShim_dev_info->bIsValidDevice = FALSE;
                                                        pShim_dev_info->bIsEventPosted = FALSE;
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not notifying the device as count has reached the max value :%d",gMaxStorageDevices);
                                                    }
                                                    else
#endif
                                                    {
                                                        if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                                                            && (isgenie_PNP_CONNECT)
#endif
                                                           )
                                                        {
                                                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                                                            pShim_dev_info->bIsEventPosted = TRUE;

                                                            if(result != OSW_OK)
                                                            {
                                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                            }
                                                            else
                                                            {
                                                                gNotifiedStorageDevicesCount++;
                                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                                            }
                                                        } //isgenie
                                                        else
                                                        {
                                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PNP Device Info notification deferred  as Genie notified UNPLUGGED ");
                                                        }
                                                    }
                                                }
                                                else
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                                }
                                            }
                                            else
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xstore_get_device_info_by_name failed errno = %d",errno);
                                            }
                                        }
                                        else
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xstore_get_num_devices failed errno = %d",errno);
                                        }
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Got USB-MSD Plugged event but no corresponding pShim_dev_info in the list ");
                                    }
#endif
                                }
#endif/*SHIM_USB_HOTPLUG_MSD_SUPPORT*/

#ifdef SHIM_ESATA_SUPPORT
                                if (res != 0)
                                { /* eSATA device */

                                    OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
                                    if(err!=OS_NO_ERR)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
                                        return;
                                    }

                                    res = SHIMStoreGetNumberOfDevices(&dev_count);
                                    OSSemPost(partition_sem);

                                    if(res == 0)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[%d]No. of storage devices %d\n",OSTimeGet(),dev_count);
                                        deviceName.name = hotplug_event.device.name;
                                        deviceName.length = hotplug_event.device.length;
                                        res = OSW_StoreGetDeviceInfoByName(deviceName,(OSW_STORAGE_DEVICE_INFO *) &sdevInfo);
                                        if(res == 0)
                                        {
                                            pShim_dev_info = malloc(sizeof(SHIM_DEV_INFO));
                                            if(pShim_dev_info == NULL)
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Got SATA Plugged event but malloc for pShim_dev_info (device list) failed. So ignoring the event ");
                                                continue;
                                            }
                                            memset(pShim_dev_info,0,sizeof(SHIM_DEV_INFO));
                                            pShim_dev_info->device_no = 0xFF;
                                            pShim_dev_info->bIsEventPosted = FALSE;
                                            pShim_dev_info->bIsValidDevice = TRUE;
                                            pShim_dev_info->hotplug_ts = time(NULL);

                                            pShim_dev_info->pnpDevInfo = malloc(sizeof(OSW_PNP_DEV_INFO));
                                            memset(pShim_dev_info->pnpDevInfo,0,sizeof(OSW_PNP_DEV_INFO));

                                            pnp_dev_info = pShim_dev_info->pnpDevInfo;

                                            result = FormCoreSATAEvent_fromXStore( &sdevInfo,pShim_dev_info->pnpDevInfo);
                                            if (result == OSW_NOT_OK)
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreSATAEvent_fromXStore failed.");
                                                continue;
                                            }

                                            result = SHIMaddDeviceToList(hotplug_event.device.name, pShim_dev_info);
                                            if(result == OSW_NOT_OK)
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                                free(pShim_dev_info->pnpDevInfo);
                                                pShim_dev_info->pnpDevInfo = NULL;
                                                free(pShim_dev_info);
                                                pShim_dev_info = NULL;
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Got SATA Plugged event but SHIMaddDeviceToList (device list) failed. So ignoring the event ");
                                                continue;
                                            }

                                             result = ata_identify(&(hotplug_event.device),&(pShim_dev_info->pnpDevInfo->bus.sata_info));
                                             if(result == OSW_OK)
                                            {
                                                if(sdevInfo.features & XSTORE_DEVICE_FEATURE_REMOVABLE)
                                                {
                                                    pShim_dev_info->pnpDevInfo->bus.sata_info.features= DEVICE_IS_REMOVABLE;
                                                }

                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOTPLUG EVENT:: New eSata Inserted: Name %s.",pnp_dev_info->bus.sata_info.device_name);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Model Number: %s****",pnp_dev_info->bus.sata_info.model_number);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Firmware Revision Number : %s****, SerialNo: %s***** ",pnp_dev_info->bus.sata_info.firmware_revision_number,pnp_dev_info->bus.sata_info.serial_number);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Features = %x ",pnp_dev_info->bus.sata_info.features);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SectorSize = %u, SectorCount (high): %u, SectorCount (low): %u ",pnp_dev_info->bus.sata_info.dev.storage.sectorSize,pnp_dev_info->bus.sata_info.dev.storage.sectorCount_high,pnp_dev_info->bus.sata_info.dev.storage.sectorCount_low);
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Total Size of the USB Disk: %lldMB \r\n",((sdevInfo.sectorCount*sdevInfo.sectorSize)/(1024 * 1024)));
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                                                pShim_dev_info->device_no = getDeviceNumber();
#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
                                                if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                                                {
                                                    pShim_dev_info->bIsValidDevice = FALSE;
                                                    pShim_dev_info->bIsEventPosted = FALSE;
                                                    USB_DBG(ALL_FEATURES,LOG_ERROR,"Not notifying the as count has reached the configured valued :%d",gMaxStorageDevices);
                                                }
                                                else
#endif
                                                {

                                                    if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                                                        && (isgenie_PNP_CONNECT)
#endif
                                                      )
                                                    {
                                                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);

                                                        pShim_dev_info->bIsEventPosted = TRUE;
                                                        if(result != OSW_OK)
                                                        {
                                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                        }
                                                        else
                                                        {
                                                            gNotifiedStorageDevicesCount++;
                                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo esata success");
                                                        }
                                                     } // isgenie
                                                     else
                                                     {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PNP Device Info notification deferred  as Genie notified UNPLUGGED ");
                                                     }
                                                }
                                            }   /* ata identify res == 0 */
                                            else
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ata_identify returned error. return value : %d",res);
                                            }
                                        }   /* xstore_get_device_info_by_name res == 0 */
                                    }   /* xstore_get_num_devices res == 0 */

                                }   /* eSATA device */

#endif /* SHIM_ESATA_SUPPORT */
                            }   /* XHOTPLUG_DEVICE_TYPE_STORAGE */
                            break;/* end XHOTPLUG_DEVICE_TYPE_STORAGE */

                            case XHOTPLUG_DEVICE_TYPE_CAM:
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for CAM device. device name ( %s ) ",hotplug_event.device.name);

                            interestedUsbDev = FALSE;
                            res = -1;
                            count = 0;
                            numberOfUsbDevices = 0;
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got PLUGGED USB Event. usb dev name ( %s ) strlen: %d.",hotplug_event.device.name,strlen(hotplug_event.device.name));
                            do
                            {
                                /* For some USB Devices, the initialization time is somewhat more than the normal time.
                                * Because of this, when we query the usb helper it is returning errors for some ioctl calls
                                * and returning the number of usb devices as zero. Hence adding this delay and retry */
                                sleep(1);
                                res = xusb_get_num_devices(&numberOfUsbDevices);
                                if (res < 0)
                                {
                                   USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_get_num_devices failed! result:%d",res);
                                }
                                count++;
                            }while ((numberOfUsbDevices == 0) && (count < MAX_USB_DEVICES_SUPPORTED));

                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"res: %d, MAX_USB_DEVICES_SUPPORTED: %d, numberOfUsbDevices: %d",res, MAX_USB_DEVICES_SUPPORTED, numberOfUsbDevices);

                            if ((res == 0) && (numberOfUsbDevices > 0)) // Got the number of usb devices from the helper
                            {
                                res = xusb_device_info_by_name(&(hotplug_event.device), &usbDevInfo);
                                if (res == 0)
                                {
                                    if  (usbDevInfo.device.name != NULL)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usbDevInfo.device.name ( %s )",usbDevInfo.device.name);
                                    }
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usbDevInfo.class ( %d [0x%x] )",usbDevInfo.class,usbDevInfo.class);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usbDevInfo.subClass ( %d ) ",usbDevInfo.subClass);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usbDevInfo.protocol ( %d ) ",usbDevInfo.protocol);

                                    if ((usbDevInfo.class == USB_CAM_DEVICE_CLASS) && \
                                        (usbDevInfo.subClass == 0x02) && \
                                        (usbDevInfo.protocol == 0x01))
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB CAM Inserted");
                                        interestedUsbDev = TRUE;
                                    }
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_device_info_by_name failed with %d.. retry with xusb_device_info_by_num",res);
                                    /* retry with xusb_device_info_by_num */
                                    for (dev_indexCount = 0; dev_indexCount < numberOfUsbDevices; dev_indexCount++)
                                    {
                                        interestedUsbDev = FALSE;
                                        /* Get the device specific information */
                                        res = xusb_device_info_by_num(dev_indexCount, &usbDevInfo);
                                        if(res == 0)
                                        {
                                            if ((usbDevInfo.class == USB_CAM_DEVICE_CLASS) && (usbDevInfo.subClass == 0x02) && (usbDevInfo.protocol == 0x01))
                                            {
                                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB CAM Inserted");
                                                interestedUsbDev = TRUE;
                                                break;
                                            }
                                        }
                                        else
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_get_num_devices failed with %d",res);
                                        }

                                    }
                                }
                            }

                            CAMusbDevAlreadyProceeded = IsUSBCamDevicePresentInDeviceList(usbDevInfo.device.name);
                            if(CAMusbDevAlreadyProceeded == TRUE)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ALERT: Device name %s is already present in SHIM device list & Hence, skipping.",usbDevInfo.device.name);
                                interestedUsbDev = FALSE;

                            }

                            if(interestedUsbDev == TRUE)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"USB CAM device %s ready to be posted !!!",hotplug_event.device.name);

                                /*maintain list of USB devices*/
                                pShim_dev_info = malloc(sizeof(SHIM_DEV_INFO));

                                if(pShim_dev_info == NULL)
                                {

                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",sizeof(SHIM_DEV_INFO));
                                    continue;
                                }

                                memset(pShim_dev_info,0,sizeof(SHIM_DEV_INFO));
                                pShim_dev_info->bIsEventPosted = FALSE;
                                pShim_dev_info->bIsValidDevice = TRUE;
                                pShim_dev_info->device_no = 0xFF;
                                pShim_dev_info->hotplug_ts = time(NULL);
                                pShim_dev_info->pnpDevInfo = malloc(sizeof(OSW_PNP_DEV_INFO));
                                memset(pShim_dev_info->pnpDevInfo,0,sizeof(OSW_PNP_DEV_INFO));

                                result = FormCoreUSBEvent(&usbDevInfo,pShim_dev_info->pnpDevInfo);
                                if (result != OSW_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBEvent failed ");
                                    freeShimDevInfo(pShim_dev_info);
                                    continue;
                                }

                                pnp_dev_info = pShim_dev_info->pnpDevInfo;

                                result = SHIMaddDeviceToList(hotplug_event.device.name, pShim_dev_info);
                                if(result != OSW_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                    freeShimDevInfo(pShim_dev_info);
                                    pShim_dev_info = NULL;
                                    continue;
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"added hotplug_event dev ( %s ) to dev list",hotplug_event.device.name);
                                }

                                if ((pShim_dev_info != NULL) && (pShim_dev_info->bIsEventPosted == FALSE))
                                {
                                    pShim_dev_info->device_no = getDeviceNumber();
                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;

                                    result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                                    if(OSW_OK != result)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo CAM PNP Device failed with error %d",result);
                                    }
                                    else
                                    {
                                        pShim_dev_info->bIsEventPosted = TRUE;
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo CAM PNP Device success ");


                                    }
                                }
                                interestedUsbDev = FALSE;
                            }
#else /* SHIM_USBCAM_DEVICE_SUPPORT */
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Alert: Got a XHOTPLUG_DEVICE_TYPE_CAM Plugin event. But, SHIM_USBCAM_DEVICE_SUPPORT is disabled.");
#endif /* SHIM_USBCAM_DEVICE_SUPPORT */
                            break;
                            case XHOTPLUG_DEVICE_TYPE_NETWORK:
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for network device. device name ( %s ) ",hotplug_event.device.name);

#if defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                                if ((gSerialDeviceConfig.vendorId != 0) && (gSerialDeviceConfig.productId != 0))
                                {
                                    /* This change is added for TataSky Vodafone dongle */
                                    for (dev_index=0; dev_index<MAX_USB_MODEM_DEVICE_CONFIG; dev_index++)
                                    {
                                        if ((gSerialDeviceConfig.vendorId == usb_modem_config[dev_index].vendor_id)
                                            && (gSerialDeviceConfig.productId == usb_modem_config[dev_index].product_id))
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Matching with Modem Device (vendor 0x%X, product 0x%X)",gSerialDeviceConfig.vendorId, gSerialDeviceConfig.productId);
                                            break;
                                        }
                                    }
                                    if(dev_index < MAX_USB_MODEM_DEVICE_CONFIG)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Not an interested device so ignore");
                                        /* This is not a network device hence just skip it */
                                        continue;
                                    }
                                }
#endif

#if defined (SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for network device. device name ( %s ) ",hotplug_event.device.name);
                                pShim_dev_info = NULL;
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT)
                                pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_NETWORK);
#endif
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                                if(pShim_dev_info == NULL) /* if network device is not present in the device list, check wifi device in the device list */
                                {
                                    pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_WIFI);
                                }
#endif

                                if(pShim_dev_info != NULL)
                                {
                                     USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for network device. device name ( %s ) ",hotplug_event.device.name);

                                    /* Once the device is binded we will get updated device name from hotplug_event.
                                        which should be updated in the device list. this may required to remove the
                                        device from list when the device is unplugged.

                                        firstly usb device is received after binded for the usb device (usbDevInfo.device)
                                        here we will get the updated device name after binding with the driver(hotplug_event.device.name)
                                    */
                                    if (FALSE == SHIMupdateDeviceToList(hotplug_event.device.name, pShim_dev_info))
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"updated device name(%s) is not added into the list", hotplug_event.device.name);
                                    }

                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;
                                    result = FormCoreUSBNetworkEvent(&(hotplug_event.device), pnp_dev_info);
                                    if (result != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBNetworkEvent failed");

                                        continue;
                                    }

                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found an Network Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %#X, Product ID: %#X, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");

                                    if (pShim_dev_info->pnpDevInfo->bus.usb.device_class == USB_COMMUNICATION_DEVICE_CLASS)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB Communication device found, notification to core is deferred");
                                        continue;
                                    }

                                    if(pShim_dev_info->bIsEventPosted == FALSE)
                                    {
                                        pShim_dev_info->device_no = getDeviceNumber();
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                                        if (pnp_dev_info->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                                        {
                                            if (gNotifiedWifiDevicesCount < MAX_NUM_WIFI_DEVICES)
                                            {
                                                wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(INVALID_WIFI_DEVICE_NUMBER);

                                                if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_index)
                                                {
                                                    gWifi.wifi_dev_info[wifi_dev_index].device_no = pShim_dev_info->device_no;
#ifdef SHIM_CONFIG_WIFI_DEFER_RESET
                            memset(gWifi.wifi_dev_info[wifi_dev_index].wifi_interface_name, 0, MAX_INTERFACE_NAME_LEN);
#endif
                                                    strncpy(gWifi.wifi_dev_info[wifi_dev_index].wifi_interface_name,
                                                            pnp_dev_info->bus.usb.device_name, MAX_INTERFACE_NAME_LEN);

                                                    if(isgenie==FALSE)
                                                    {
                                                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                                                    }

                                                    if(result != OSW_OK)
                                                    {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                        gWifi.wifi_dev_info[wifi_dev_index].device_no = INVALID_WIFI_DEVICE_NUMBER;
                                                        memset(gWifi.wifi_dev_info[wifi_dev_index].wifi_interface_name,0, MAX_INTERFACE_NAME_LEN);
                                                    }
                                                    else
                                                    {
                                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                                        ++gNotifiedWifiDevicesCount;
                                                        pShim_dev_info->bIsEventPosted = TRUE;
                                                    }
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi device is plugged!! device_type[USB-WiFi] device_no[%d]", pShim_dev_info->device_no);
                                                }
                                                else
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"wifi_dev_index = %d",wifi_dev_index);
                                                }
                                            }
                                            else
                                            {
                                                pShim_dev_info->bIsValidDevice = FALSE; /* to avoid unposted notification later */
                                                USB_DBG(ALL_FEATURES,LOG_ERROR,"Not notifying the wifi device as count has reached the configured value :%d",gNotifiedWifiDevicesCount);
                                            }
                                        }
                                        else
#endif /*SHIM_USB_HOTPLUG_WIFI_SUPPORT*/
                                        {
                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"other network device is plugged!!");
                                            if(isgenie==FALSE)
                                            {
                                                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                                                pShim_dev_info->bIsEventPosted = TRUE;
                                                if(result != OSW_OK)
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                }
                                                else
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                                }
                                            } // isgenie
                                        }
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                    }
                                }
                                else
                                {
                                    /* got Network event without prior USB event */
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got unknown USB-network Plugged event! but no pShim_dev_info in the list ");
                                }
#endif /* SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT */
                            }
                            break; /* end XHOTPLUG_DEVICE_TYPE_NETWORK */

                            case XHOTPLUG_DEVICE_TYPE_SERIAL: /* once the usb modem device is binded */
                            {
#if defined(SHIM_USB_MODEM_SUPPORT)
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for serial device. device name ( %s )",hotplug_event.device.name);

#if defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                                for (dev_index=0; dev_index<MAX_USB_MODEM_DEVICE_CONFIG; dev_index++)
                                {
                                    if ((gSerialDeviceConfig.vendorId == usb_modem_config[dev_index].vendor_id)
                                        && (gSerialDeviceConfig.productId == usb_modem_config[dev_index].product_id))
                                    {
                                        break;
                                    }
                                }
                                if(dev_index < MAX_USB_MODEM_DEVICE_CONFIG)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"dev_index = %d device name ( %s ) usb_modem_config[dev_index].modem_config_data.serial_device = %s",dev_index, hotplug_event.device.name, usb_modem_config[dev_index].modem_config_data.serial_device);
                                    if(strcmp(hotplug_event.device.name, usb_modem_config[dev_index].modem_config_data.serial_device) != 0)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Not a desired serial devices so skipping it");
                                        continue;
                                    }
                                }
#endif

                                result = SHIMaddDeviceToList(hotplug_event.device.name, pShim_dev_info);
                                if(result != OSW_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No memory");
                                    freeShimDevInfo(pShim_dev_info);
                                    continue;
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"added hotplug_event dev ( %s ) to dev list",hotplug_event.device.name);
                                }
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                                if (FALSE == SHIM_hotPlugSerialDevice(hotplug_event, gSerialDeviceConfig.device.name, &serialDeviceInfo))
#else
                                if (FALSE == SHIM_hotPlugSerialDevice(hotplug_event, usbDevInfo.device.name, &serialDeviceInfo))
#endif
                                {
                                    continue;
                                }

#endif /* SHIM_USB_MODEM_SUPPORT */
                            }
                            break; /* end XHOTPLUG_DEVICE_TYPE_SERIAL */
#ifdef SHIM_USB_TUNER_SUPPORT
                            case XHOTPLUG_DEVICE_TYPE_TUNER: /* tod - vedha : make it as internal function */
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for tuner device. device name ( %s )",hotplug_event.device.name);
                                if (OK !=  SHIM_HandleUSBTunerPlug(&hotplug_event))
                                {
                                    continue;
                                }
                            }
                            break; /* end XHOTPLUG_DEVICE_TYPE_TUNER */
#endif/*SHIM_USB_TUNER_SUPPORT*/
#ifdef SHIM_HID_DEVICE_SUPPORT
                            case XHOTPLUG_DEVICE_TYPE_HID:
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for HID device. device name ( %s )",hotplug_event.device.name);

                                pShim_dev_info = NULL;
                                pShim_dev_info =  SHIMgetDeviceFromList(usbDevInfo.device.name); /*THIS FUNCTION works with hotplug successfully*/

                                if(pShim_dev_info != NULL)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for XHOTPLUG_DEVICE_TYPE_HID. ");
                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;
                                      result = FormCoreUSBHIDEvent(&(hotplug_event.device), pnp_dev_info);/*forming usb HID event with usb device info */
                                        if(result != OSW_OK)
                                          {
                                             USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBHIDEvent failed ");
                                             continue;
                                           }
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOTPLUG EVENT:: New HID Inserted: Name %s.",hotplug_event.device.name);
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor_string: %s",pnp_dev_info->bus.usb.vendor_name);
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                                              USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                                                if(pShim_dev_info->bIsEventPosted == FALSE)
                                                {
                                                   pShim_dev_info->device_no = getDeviceNumber();
                                                     if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                                                       && (isgenie_PNP_CONNECT)
#endif
                                )
                                                          {
                                                              result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                                                                if(result != OSW_OK)
                                                                 {
                                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                                                  }
                                                                else
                                                                 {
                                                                    pShim_dev_info->bIsEventPosted = TRUE;
                                                                    gNotifiedHIDDevicesCount++;
                                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                                                  }
                                                           } //isgenie
                                                        else
                                                        {
                                                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PNP Device Info notification deferred  as Genie notified UNPLUGGED ");
                                                        }
                                                    }
                                                else
                                                {
                                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                                }
                                     }
                                     else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Got USB-HID Plugged event but no corresponding pShim_dev_info in the list ");
                                    }
                            }
                            break; /*End HID device*/
#endif /*SHIM_HID_DEVICE_SUPPORT*/
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
                            case XHOTPLUG_DEVICE_TYPE_BLUETOOTH:
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for BT  device name ( %s )",hotplug_event.device.name);
                                if(strncmp(hotplug_event.device.name, "acl", 3) == 0)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"string name contains acl so ignore this device");
                                    break;
                                }

                                pShim_dev_info = NULL;
                                pShim_dev_info = SHIMgetBluetoothDeviceFromList(OSW_USB_DEV_TYPE_BLUETOOTH);

                                if(pShim_dev_info != NULL)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got hotplug event for XHOTPLUG_DEVICE_TYPE_BLUETOOTH. ");
                                    pShim_dev_info->device_no = getDeviceNumber();
                                    pnp_dev_info = pShim_dev_info->pnpDevInfo;
                                    result = FormCoreUSBBluetoothEvent(&(hotplug_event.device), pnp_dev_info);/*forming usb Bluetoth event with usb device info */
                                    if(result != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBBluetoothEvent failed ");
                                        continue;
                                    }

                                    /* Not calling FormCoreEvent() because name to be queried from BT Helper */

                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOTPLUG EVENT:: New BT device Inserted: name %s", hotplug_event.device.name);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor_string: %s",pnp_dev_info->bus.usb.vendor_name);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %u, Product ID: %u, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                                    result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);

                                    pShim_dev_info->bIsEventPosted = TRUE;
                                    if(result != OSW_OK)
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                    }
                                }
                            }
                            break; /*End Bluetooth device*/
#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */
                            default:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown device type: %#x ", hotplug_event.device_type);
                                break;
                        }
                    /* end switch hotplug_event.device_type */
                    }
                }
                else
                {   /* Got an un-plugged event */
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," [%d]Got device unplugged event.... device type %#x",OSTimeGet(),hotplug_event.device_type);
                    /*
                        if the wifi device is unplugged, then hot unplug will be notified 2 times
                        first one is for updated device name after binding with the driver(hotplug_event.device.name)
                        second one is for the device name which is binded for the usb device (usbDevInfo.device)
                    */
#ifdef SHIM_USB_MODEM_SUPPORT
                    if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_SERIAL)
                    {
                        /*
                        we need not handle the unplugged event for SERIAL device.
                        since we will get 2 un-plugged event notification from HOTPLUG_HELPER,
                        first for XHOTPLUG_DEVICE_TYPE_SERIAL and second for XHOTPLUG_DEVICE_TYPE_USB for the same device.
                        */

                        tempShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);
                        if(tempShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }
                        else
                        {
                            pShim_dev_info = tempShim_dev_info;
                        }
                        if(isgenie==FALSE)
                        {
                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                        }
                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"after CORENotifyPnPDeviceInfo");
                        }

                        SHIMremoveDeviceFromList(hotplug_event.device.name);

                        gSerialDeviceConfig.vendorId    = 0x00;
                        gSerialDeviceConfig.productId   = 0x00;
                        gSerialDeviceConfig.isUsbModeSwitched = FALSE;
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                        memset(gSerialDeviceConfig.device.name,0,NDS_MAX_DEV_LENGTH);
#endif

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," USB Modem device is unplugged ");
                    }
                    else
#endif
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                    if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_CAM)
                    {
                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB CAM device %s unplugged....",hotplug_event.device.name);

                        pShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);

                        if(pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }

                        if ((pShim_dev_info != NULL) && (pShim_dev_info->bIsEventPosted == FALSE))
                        {

                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }
                            continue;
                        }

                        if (pShim_dev_info != NULL)
                        {
                            if (pShim_dev_info->bIsEventPosted == TRUE)
                            {
                                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);

                                if(OSW_OK != result)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo CAM PNP Device failed with error %d",result);
                                }
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            }

                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }

                            if (pShim_dev_info != NULL)
                            {
                                freeShimDevInfo(pShim_dev_info);
                                pShim_dev_info = NULL;
                            }
                        }
                    }
                    else
#endif /* SHIM_USBCAM_DEVICE_SUPPORT */
                    if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_USB)
                    {
                        pShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);
                        if(pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT

                        if(pShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_MSD)
                        {
                            if(SHIMPanoramaUpdateParam(PAN_PARAM_U_USB_HOST_i_DEV_i_CAPACITY, SHIM_USB_DEVICE_UNPLUGGED, (void *) pShim_dev_info->pnpDevInfo)==OK)
                            {/*2nd parameter is 0 to indicate Panorama Updation that the device has been unplugged*/
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUPDATE PARAM was successful ");
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed");
                            }
                        }
#endif
                        if (pShim_dev_info->bIsEventPosted == FALSE)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }
                            continue;
                        }
                        if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                            && (isgenie_PNP_CONNECT)
#endif
                          )

                        {
                            /* here the unplugged notification is for USB-modem also */
                            result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," PNP Device Info notification deferred  as Genie notified UNPLUGGED ");
                        }
                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
#ifdef SHIM_HID_DEVICE_SUPPORT
                         if (pShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_HID)
                            {
                                gNotifiedHIDDevicesCount--;
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success for HID device");
                            }
                         else
#endif       /**SHIM_HID_DEVICE_SUPPORT*/
                            {
                                if (gNotifiedStorageDevicesCount > 0)
                                {
                                    gNotifiedStorageDevicesCount--;
                                }
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                                if (pShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"WiFi Device unplugged!! device type [USB] device_no[%d] device_name[%s]",
                                                    pShim_dev_info->device_no,
                                                    pShim_dev_info->pnpDevInfo->bus.usb.device_name);

                                    wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(pShim_dev_info->device_no);
                                    if (wifi_dev_index != INVALID_WIFI_DEVICE_INDEX)
                                    {
                                        --gNotifiedWifiDevicesCount;
                                        gWifi.scan_requested = FALSE;
                                        gWifi.num_scan_entries = 0;
                                        memset(&gWifi.wifi_dev_info[wifi_dev_index],0,sizeof(OSW_WIFI_DEVICE_GENERAL_INFO));
                                        gWifi.wifi_dev_info[wifi_dev_index].device_no = INVALID_WIFI_DEVICE_NUMBER;
                                    }
                                    else
                                    {
                                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_GetSlotToUpdateWifiDevInfo wifi_dev_index = %d", wifi_dev_index);
                                    }
                                }
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */
                            }
                        }

                        result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                        }

                    }
#ifdef SHIM_USB_TUNER_SUPPORT
                    else if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_TUNER)
                    {
                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB Tuner device unplugged....");

                        if ( OK != SHIM_HandleUsbTunerUnplug( &hotplug_event ) )
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HandleUsbTunerUnplug  failed");
                            continue;
                        }
                    }
#endif /* SHIM_USB_TUNER_SUPPORT */
                    else if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_SOUND)
                    {
#ifdef SHIM_PCM_HELPER_SUPPORT

                        g_is_44_1_suported = false;

                        HDISHIM_EnablePCMMixing(0,FALSE);

                        if(dev_started== true)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PCM Device is in started stated state hence stopping the device");
                            gPcmVtableV2.stop(pcmHandler[0]);
                        }
                        result = gPcmVtableV2.close(pcmHandler[0]);
                        if(result!=OSW_OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"pcm_close failed");
                        }
#endif
                    }
                     else if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_HID)
                          {
#ifdef  SHIM_HID_DEVICE_SUPPORT
                        pShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);
                        if(pShim_dev_info == NULL)
                        {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }
                        else if (pShim_dev_info->bIsEventPosted == FALSE)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }

                            continue;
                        }
                        else
                        {           /* eSATA Device */
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOT-UNPLUG EVENT:: HID device Removed: Name %s.",hotplug_event.device.name);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                            if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                               && (isgenie_PNP_CONNECT)
#endif
                              )
                            {
                                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);

                                if(result == OSW_NOT_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                }
                                else
                                {
                                    gNotifiedHIDDevicesCount--;
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                }
                            }
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }
                        }
#endif /* SHIM_HID_DEVICE_SUPPORT */
                    }
                    else if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_STORAGE)
                    {
#if defined(SHIM_USB_HOTPLUG_MSD_SUPPORT) || defined(SHIM_ESATA_SUPPORT)
                        pShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);
                        if(pShim_dev_info == NULL)
                        {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }
                        else if (pShim_dev_info->bIsEventPosted == FALSE)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }

                            continue;
                        }
                        else
                        {           /* eSATA Device */
#ifdef SHIM_ESATA_SUPPORT
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOT-UNPLUG EVENT:: MSD Removed: Name %s.",hotplug_event.device.name);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                            if((isgenie==FALSE)
#ifdef SHIM_GENIE_TOOL_SUPPORT
                               && (isgenie_PNP_CONNECT)
#endif
                              )
                            {
                                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);

                                if(result == OSW_NOT_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                }
                                else
                                {
                                    if (gNotifiedStorageDevicesCount > 0)
                                    {
                                        gNotifiedStorageDevicesCount--;
                                    }
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success");
                                }
                            }
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }
#endif /* SHIM_ESATA_SUPPORT */
                        }
#endif /* SHIM_USB_HOTPLUG_MSD_SUPPORT || SHIM_ESATA_SUPPORT */
                    }
                    else if (hotplug_event.device_type == XHOTPLUG_DEVICE_TYPE_NETWORK)
                    {
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) || defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB Network device unplugged....");

#if defined(SHIM_WIFI_DONGLE_POWER_DOWN_DEFINED)
                        retstatus = OSW_WifiPowerControl(hotplug_event.device.name, OSW_PNP_USB_WIFI_POWER_OFF);

                        if (retstatus != OSW_OK)
                        {
                          USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_WifiPowerControl() FAILED");
                        }
#endif /*SHIM_WIFI_DONGLE_POWER_DOWN_DEFINED : To power down the wifi dongle before removing it.*/
                        pShim_dev_info = SHIMgetDeviceFromList(hotplug_event.device.name);
                        if(pShim_dev_info == NULL)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s not found in the list",hotplug_event.device.name);
                            continue;
                        }
                        else if (pShim_dev_info->bIsEventPosted == FALSE)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",hotplug_event.device.name);
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }

                            continue;
                        }
                        else
                        {           /* Network/wifi Device */
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HOT-UNPLUG EVENT:: Network device Removed: Name %s.",hotplug_event.device.name);
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

                            if(isgenie==FALSE)
                            {
                                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                                if(result == OSW_NOT_OK)
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                                }
                                else
                                {
                                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo success");
                                }
                            }

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
                            if (pShim_dev_info->pnpDevInfo->bus.usb.usb_devtype == OSW_USB_DEV_TYPE_WIFI)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Wifi Device unplugged!! device type [USB-Network] device_no[%d] device_name[%s]",
                                                    pShim_dev_info->device_no,
                                                    pShim_dev_info->pnpDevInfo->bus.usb.device_name);

                                wifi_dev_index = SHIM_GetSlotToUpdateWifiDevInfo(pShim_dev_info->device_no);
                                if (wifi_dev_index != INVALID_WIFI_DEVICE_INDEX)
                                {
                                    --gNotifiedWifiDevicesCount;
                                    gWifi.scan_requested = FALSE;
                                    gWifi.num_scan_entries = 0;
#ifndef SHIM_CONFIG_WIFI_DEFER_RESET
                                    memset(&gWifi.wifi_dev_info[wifi_dev_index],0,sizeof(OSW_WIFI_DEVICE_GENERAL_INFO));
#endif
                                    gWifi.wifi_dev_info[wifi_dev_index].device_no = INVALID_WIFI_DEVICE_NUMBER;
#ifdef SHIM_CONFIG_WIFI_DEFER_RESET
                    gWifi.wifi_dev_info[wifi_dev_index].supportingOperatingModes = 0;
                    gWifi.wifi_dev_info[wifi_dev_index].features = 0;
                    gWifi.wifi_dev_info[wifi_dev_index].dianosticsType = 0;
#endif
                                }
                            }
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

                            /* updated device name will be removed here */
                            result = SHIMremoveDeviceFromList(hotplug_event.device.name);
                            if(result == OSW_NOT_OK)
                            {
                                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMremoveDeviceFromList failed");
                            }
                        }
#endif/*SHIM_USB_HOTPLUG_NETWORK_SUPPORT || SHIM_USB_HOTPLUG_WIFI_SUPPORT */
                    } /* XHOTPLUG_DEVICE_TYPE_NETWORK */
                }   /* Unplugged event */
            }
        /* ~end~  events for hot-plug device*/
        }
#ifdef SHIM_CONFIG_WIFI_SUPPORT
        else if (gpollfds[1].revents == POLLIN  && gpollfds[1].fd == gWifi.fd) /*events for wifi device*/
        {
            memset(&wifi_event,0,sizeof(XWifiEvent));
            res = xwifi_get_event(gWifi.fd, &wifi_event);

            if (res < 0 )
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get wifi event, errno:%d(%s)", errno, strerror(errno));
                continue;
            }

            wifi_dev_index = SHIM_GetWfiDevIndexByDevName(wifi_event.ifName);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xwifi_get_event: wifi_dev_index = %d", wifi_dev_index);

            if(INVALID_WIFI_DEVICE_INDEX != wifi_dev_index)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xwifi_get_event: fd[%d] event[%d] ifname[%s]", gWifi.fd, wifi_event.event, gWifi.wifi_dev_info[wifi_dev_index].wifi_interface_name);

                switch(wifi_event.event)
                {
                    case XWIFI_EVENT_SCAN_COMPLETED:
                    {
                        if (gWifi.scan_requested == TRUE)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_SCAN_COMPLETED: notify to CORE!!");
                            CORENotifyWifiEvent(OSW_PNP_USB_WIFI_SCAN_COMPLETED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                            gWifi.scan_requested = FALSE;
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"scan_Requested[%d]", gWifi.scan_requested);
                        }
                        break;
                    }
                    case XWIFI_EVENT_CONNECTION_ESTABLISHED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }
                    case XWIFI_EVENT_CONNECTION_DROPPED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_CONNECTION_DROPPED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_CONNECTION_DROPPED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }
                    case XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }

                    case XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }
                    case XWIFI_EVENT_WPS_REGISTRATION_FAILED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }

                    case XWIFI_EVENT_WPS_INVALID_PIN:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_WPS_INVALID_PIN: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_WPS_INVALID_PIN, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }
                    case XWIFI_EVENT_AP_STA_ASSOCIATED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }
                    case XWIFI_EVENT_AP_STA_DISASSOCIATED:
                    {
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED: notify to CORE!!");
                        CORENotifyWifiEvent(OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED, gWifi.wifi_dev_info[wifi_dev_index].device_no);
                        break;
                    }

                    default:
                        break;
                }
            /* Switch (wifi_event.event) */
            }
        }
        /*events for wifi device*/
#endif /* SHIM_CONFIG_WIFI_SUPPORT */
           /* xhotplug_get_event res == 0 */
    }   /* while(1) */

    /* This will not be hit normally */
    xhotplug_close_event_queue(event_fd);
    xhotplug_terminate();
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}
#endif   /* SHIM_USB_HOTPLUG_SUPPORT || SHIM_ESATA_SUPPORT */

int  SHIM_GetNoOfUSBDevicePerType( OSW_USB_DEV_TYPE usbdevtype)
{
    shim_devices_t *ptempdevlist = NULL;
    int count = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"usbdevtype %d",usbdevtype);

    ptempdevlist =  deviceInfoList;

    while ( NULL != ptempdevlist )
    {
        if ( usbdevtype == ptempdevlist ->devInfo ->pnpDevInfo ->bus.usb.usb_devtype )
        {
            ++count;
        }
        ptempdevlist = ptempdevlist ->next;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"count %d",count);

    return count;
}


#ifdef SHIM_USB_MODEM_SUPPORT
#ifdef NO_CODE
/************************************************************************
 *    char* skipSpaces(char *str)
 *    FUNCTION   -  This API will skip any white spaces in the string
 *    INPUTS       -   string
 *    OUTPUTS    -   string - with white spaces skipped
 ***********************************************************************/
static char *skipSpaces(char *str)
{
    while ((*str!='\0') && (*str == ' ')) str++;
    return str;
}

/************************************************************************
 *    int SHIMgetMaskDeviceDetails(char * str, const char * token, MASK_DEVICE_DETAILS *deviceDetails)
 *    FUNCTION   -  This API will fill the details about the device that should be ignored by the middleware
 *    INPUTS       -   string, token
 *    OUTPUTS    -   value
 ***********************************************************************/
static OSW_STATUS SHIMReadSerialDeviceId(char * str, const char * token, SERIAL_DEVICE_CONFIG_INFO *deviceDetails)
{
   char *pos=NULL;
   int retval=OSW_OK;
    do
    {
        pos=strstr(str,token);
        if (!pos)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Could not find the token in the string");
            retval= OSW_NOT_OK;
            break;
        }
        pos=(pos+strlen(token));
        pos=skipSpaces(pos);
        if (*pos++ != '=')
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid string. \"=\" not present");
            retval=OSW_NOT_OK;
            break;
        }
        sscanf(pos,"%lx,%lx",&deviceDetails->vendorId,&deviceDetails->productId);
    }while(0);

  return retval;
}
#endif /* NO_CODE */

static void SwitchMSDtoModem(OSW_USB_DEV_INFO usb, DeviceName     device)
{
    int dev_index,rval =0;
    BOOLEAN isDeviceFound = FALSE;
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
    XUSBModeSwitchData usbModeSwitchData =  {0};
#endif

    for (dev_index=0; dev_index<MAX_USB_MODEM_DEVICE_CONFIG; dev_index++)
    {
        if (usb.vendor_id == usb_modem_config[dev_index].vendor_id /* product id of MSD from USB modem device */
            && usb.product_id == usb_modem_config[dev_index].product_id )
        {
            isDeviceFound = TRUE;
            gSerialDeviceConfig.vendorId    = usb_modem_config[dev_index].vendor_id;
            gSerialDeviceConfig.productId   = usb_modem_config[dev_index].product_id;
            break;
        }
    }

    if (isDeviceFound == TRUE)
    {
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"received Plugged event for USB-MSD! vendorId[%#x] productId[%#x] devName[%s]",
            usb.vendor_id, usb.product_id,device.name);
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
        usbModeSwitchData.switchType = XUSB_MODE_SWITCH_TYPE_TARGET_ID;
        usbModeSwitchData.u.targetId.targetVendorId = usb_modem_config[dev_index].modem_config_data.target_vendor_id;
        usbModeSwitchData.u.targetId.targetProductId = usb_modem_config[dev_index].modem_config_data.target_product_id;
        usbModeSwitchData.messageContent = (char *)usb_modem_config[dev_index].modem_config_data.message_content;
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"received Plugged event for USB-MSD! target_vendor_id[%#x] target_product_id[%#x] message_content[%s]",
            usbModeSwitchData.u.targetId.targetVendorId, usbModeSwitchData.u.targetId.targetProductId, usbModeSwitchData.messageContent);

        rval = xusb_switch_mode_ex(&device, &usbModeSwitchData); /* pnp_dev_info->bus.usb.device_name */
#else
        rval = xusb_switch_mode(&device); /* pnp_dev_info->bus.usb.device_name */
#endif

    /*
     * CDETS=>CSCyg90055:[7252] STB auto reboots after booting up to AV when the CDMA USB dongle is connected and booted up
     * The return value XUSB_ERROR_TRANSFER_NO_DEVICE means LIBUSB_ERROR_NO_DEVICE. This return value should not be treated as error becuase,
     * when mode-switch command sent to the device, the mode is changed from USB-MSD to modem and disconnected the device before complete the bulk transfer.
     * ie., before the event checking handler is called. When the event checker is called, there are three events queued including the one which confirm
     * the bulk transfer, but there is no mechanism to handle it in libusb, so this error should be ignored.
     */
    if ((rval < 0) && (rval != XUSB_ERROR_TRANSFER_NO_DEVICE))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xusb_switch_mode failed");
        }
        else
        {
            gSerialDeviceConfig.isUsbModeSwitched = TRUE;
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB switch from  - MSD to Modem isUsbModeSwitched[%d]", gSerialDeviceConfig.isUsbModeSwitched);
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"prodId:%#x vendorId:%#x", usb.product_id, usb.vendor_id);
        }
    }

    return;
}
#endif /* SHIM_USB_MODEM_SUPPORT */


#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined (SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
/* This function checks the token string and returns a token integer */
void SHIM_CheckUsbDeviceToken (const char *str, USHORT *token)
{
    uint32_t idx=0;

    *token = PNP_DEVICE_CONFIG_INVALID_TOKEN;
    for (idx=0;idx<PNP_DEVICE_CONFIG_MAX_TOKEN_SIZE;idx++)
    {
        if (strstr (str,gusbDeviceToken[idx].token_str) != NULL)
        {
            *token = idx;
            break;
        }
    }
    return;
}

static void GetUsbDeviceConfig(char* str, OSW_USB_DEVICE_CONFIG_INFO *usbDeviceConfigInfo)
{
    USHORT usb_devtype, vendor_id, product_id, class_id, subclass_id, protocol;
    USHORT configIndex = 0;

    while(*str)
    {
        if(*str != '=')
        {
            str++;
            continue;
        }
        str++;
        sscanf(str,"%lx,%lx,%lx,%lx,%lx,%lx",&usb_devtype, &vendor_id, &product_id, &class_id, &subclass_id, &protocol);
        usbDeviceConfigInfo->usb_devtype  = usb_devtype;
        usbDeviceConfigInfo->vendor_id      = vendor_id;
        usbDeviceConfigInfo->product_id     = product_id;
        usbDeviceConfigInfo->device_class  = class_id;
        usbDeviceConfigInfo->sub_class      = subclass_id;
        usbDeviceConfigInfo->protocol        = protocol;
        usbDeviceConfigInfo->configIndex = configIndex;  /* dummy assignment!. usb.cfg file is obsolete */

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usb_devtype[%d] vendorId[%#X] product_id[%#X] class[%#X] sub_class[%#X] protocol[%#X]",
            usb_devtype,
            vendor_id,
            product_id,
            class_id,
            subclass_id,
            protocol);

        break;
    }

    return;
}

/************************************************************************
 *    int SHIMGetUsbDeviceConfig(void)
 *    FUNCTION   -  This API will read the Mask Device configuration file
 *    INPUTS       -   None
 *    OUTPUTS    -   -if success it returns 0, otherwise it returns -1 for failure.
 ***********************************************************************/
int SHIMGetUsbDeviceConfig(void)
{
    int retval= 0;
    FILE *fp;
    char *str;
    char line[PNP_DEVICE_CONFIG_FILE_LINE_LEN];
    USHORT busType = PNP_DEVICE_CONFIG_INVALID_TOKEN;
    int dev_index=0,line_no=1, usbModemDeviceIndex = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    fp = fopen(USB_CONFIG_FILE_NAME,"r");
    if (!fp)
    {
      USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Opening the usb.cfg file failed");
      return -1;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the %s file to read the msd test params ",USB_CONFIG_FILE_NAME);

    while(fgets(line,PNP_DEVICE_CONFIG_FILE_LINE_LEN,fp))
    {
        if(*line == '[')
        {
            str=line;

            SHIM_CheckUsbDeviceToken(str,&busType);

            switch (busType)
            {
                case OSW_BUS_TYPE_USB:
                {
                    if (*str)
                    {
                        GetUsbDeviceConfig(str, &gusbConfig[dev_index]);

                        switch (gusbConfig[dev_index].usb_devtype)
                        {
                            case OSW_USB_DEV_TYPE_MSD:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](MSD)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;
                            case OSW_USB_DEV_TYPE_NETWORK:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](Network/Ethernet)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;
                            case OSW_USB_DEV_TYPE_WIFI:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](Wifi)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;
                            case OSW_USB_DEV_TYPE_MODEM:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](Modem/Serial)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
#if defined(SHIM_USB_MODEM_SUPPORT)
                                usb_modem_config[usbModemDeviceIndex].usb_devtype= gusbConfig[dev_index].usb_devtype;
                                usb_modem_config[usbModemDeviceIndex].vendor_id = gusbConfig[dev_index].vendor_id;
                                usb_modem_config[usbModemDeviceIndex].product_id = gusbConfig[dev_index].product_id;
                                usb_modem_config[usbModemDeviceIndex].device_class = gusbConfig[dev_index].device_class;
                                usb_modem_config[usbModemDeviceIndex].sub_class = gusbConfig[dev_index].sub_class;
                                usb_modem_config[usbModemDeviceIndex].protocol = gusbConfig[dev_index].protocol;
                                usb_modem_config[usbModemDeviceIndex].configIndex = gusbConfig[dev_index].configIndex;
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
                                usb_modem_config[usbModemDeviceIndex].modem_config_data.target_vendor_id    = gusbConfig[dev_index].modem_config_data.target_vendor_id;
                                usb_modem_config[usbModemDeviceIndex].modem_config_data.target_product_id   = gusbConfig[dev_index].modem_config_data.target_product_id;
                                usb_modem_config[usbModemDeviceIndex].modem_config_data.active_interface    = gusbConfig[dev_index].modem_config_data.active_interface;
                                strcpy(usb_modem_config[usbModemDeviceIndex].modem_config_data.message_content, gusbConfig[dev_index].modem_config_data.message_content);
                                strcpy(usb_modem_config[usbModemDeviceIndex].modem_config_data.serial_device, gusbConfig[dev_index].modem_config_data.serial_device);
#endif
#endif /* SHIM_USB_MODEM_SUPPORT */
                                ++ usbModemDeviceIndex;

                                break;
                            case OSW_USB_DEV_TYPE_TUNER:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](Tuner)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;

                            case OSW_USB_DEV_TYPE_CAM:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](CAM)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;

                            case OSW_USB_DEV_TYPE_INVALID:
                            default:
                                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> Type[%d](invalid)",
                                    dev_index,gusbConfig[dev_index].usb_devtype);
                                break;
                        }

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"vendorId[%#X] product_id[%#X] class[%#X] sub_class[%#X] protocol[%#X]",
                            gusbConfig[dev_index].vendor_id,
                            gusbConfig[dev_index].product_id,
                            gusbConfig[dev_index].device_class,
                            gusbConfig[dev_index].sub_class,
                            gusbConfig[dev_index].protocol);

                        break;
                    }
                }
                    break;
                case OSW_BUS_TYPE_SATA:/* todo: */
                default:
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USB %d> invalid configuration",
                        dev_index,gusbConfig[dev_index].usb_devtype);
                    break;
            }
            dev_index++;
        }
        line_no++;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"number of usb device(s) configured in usb.cfg file: %d",dev_index);
    gmaxPnpDevices = dev_index;
    fclose(fp);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}


void SHIMUpdateUsbDeviceConfig(USHORT dev_index, OSW_USB_DEVICE_CONFIG_INFO usbConfig)
{
    gusbConfig[dev_index].usb_devtype = usbConfig.usb_devtype;
    gusbConfig[dev_index].vendor_id = usbConfig.vendor_id;
    gusbConfig[dev_index].product_id = usbConfig.product_id;
    gusbConfig[dev_index].device_class = usbConfig.device_class;
    gusbConfig[dev_index].sub_class = usbConfig.sub_class;
    gusbConfig[dev_index].protocol = usbConfig.protocol;
    gusbConfig[dev_index].configIndex = usbConfig.configIndex;
}

#if defined(SHIM_USB_MODEM_SUPPORT)
void SHIMUpdateUsbModemDeviceConfig(USHORT dev_index, OSW_USB_DEVICE_CONFIG_INFO usbModemConfig)
{
    usb_modem_config[dev_index].usb_devtype = usbModemConfig.usb_devtype;
    usb_modem_config[dev_index].vendor_id = usbModemConfig.vendor_id;
    usb_modem_config[dev_index].product_id = usbModemConfig.product_id;
    usb_modem_config[dev_index].device_class = usbModemConfig.device_class;
    usb_modem_config[dev_index].sub_class = usbModemConfig.sub_class;
    usb_modem_config[dev_index].protocol = usbModemConfig.protocol;
    usb_modem_config[dev_index].configIndex = usbModemConfig.configIndex;
#if defined (SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
    usb_modem_config[dev_index].modem_config_data.target_vendor_id  = usbModemConfig.modem_config_data.target_vendor_id;
    usb_modem_config[dev_index].modem_config_data.target_product_id = usbModemConfig.modem_config_data.target_product_id;
    usb_modem_config[dev_index].modem_config_data.active_interface  = usbModemConfig.modem_config_data.active_interface;
    strcpy(usb_modem_config[dev_index].modem_config_data.message_content, usbModemConfig.modem_config_data.message_content);
    strcpy(usb_modem_config[dev_index].modem_config_data.serial_device, usbModemConfig.modem_config_data.serial_device);
#endif
}
#endif /* SHIM_USB_MODEM_SUPPORT */

void SHIMUpdateMaxPnpDevices(USHORT numOfDevices)
{
    gmaxPnpDevices = numOfDevices;
}

void SHIMResetUsbConfig(void)
{
    memset(&gusbConfig, 0, sizeof(OSW_USB_DEVICE_CONFIG_INFO) );
}
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT*/

#ifdef SHIM_PCM_HELPER_SUPPORT
static OSW_STATUS SHIMPcmDeviceOpen(UBYTE dev_no)
{
    OSW_STATUS status =OSW_OK;
    int32_t retval=0;
    int i=0;
    uint8_t pcmDeviceName[NDS_MAX_DEV_LENGTH];

    uint32_t NoOfPcmDevices=0; /*number of PCM devices the helper supports*/
    XPCM_DeviceInfo pcmDeviceInfo;
    XPCM_DeviceConfig pcmDeviceConfig;/*to configure the pcm helper device*/


    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    retval=gPcmVtableV2.get_num_devices(&NoOfPcmDevices);

    if(retval!=0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"get num of devices failed with retval=%d",retval);
        return OSW_NOT_OK;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"num of PCM devices supported by helper=%d",NoOfPcmDevices);
        if(NoOfPcmDevices==0)
        {
            /*add an error message*/
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"no PCM Device found");
            return OSW_NOT_OK;

        }
        else if(NoOfPcmDevices>MAX_NUM_MIC_DEVICES)
        {
            NoOfPcmDevices=MAX_NUM_MIC_DEVICES;
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"restricting max no of PCM devices supported to %d",NoOfPcmDevices);
        }

    }

    if(pcmHandler==NULL)
    {
        pcmHandler=calloc(NoOfPcmDevices,sizeof(xpcm_handle_t));
        if(pcmHandler==NULL)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"memory allocation for pcmHandler failed");
            return  OSW_NOT_OK;
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Memory was allocated to pcmHandler ");
        }
    }
    for(i=0;i<NoOfPcmDevices;i++)
    {
        memset(&shimPcmData,0,sizeof(SHIM_PCM_DATA)* MAX_NUM_MIC_DEVICES);
        memset(&pcmDeviceInfo,0,sizeof(XPCM_DeviceInfo));
        memset(pcmDeviceName,0,sizeof(pcmDeviceName));
        pcmDeviceInfo.deviceName.name = (char*)pcmDeviceName;

        if(pcmDeviceInfo.deviceName.name==NULL)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"memory allocation failed for PCM device name");
            status=OSW_NOT_OK;
            break;
        }
        pcmDeviceInfo.deviceName.length=NDS_MAX_DEV_LENGTH;
        retval=gPcmVtableV2.get_device_info_by_num(i,&pcmDeviceInfo);
        if(retval!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"get device info by number failed for device no=%d with retval=%d",i,retval);
            status=OSW_NOT_OK;
            break;
        }
        else
        {
            if(pcmDeviceInfo.deviceType==XPCM_DEVICE_TYPE_CAPTURE)
            {

               /*printing the PCM device infomation*/
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," pcmDeviceInfo[i].deviceType is XPCM_DEVICE_TYPE_CAPTURE ");
                USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"{device name=%s,\n device no=%d,\n pitchAlgorithms=%d\nsampleRates=%d\nsampleFormats=%d\nsampleSizes=%d}",pcmDeviceInfo.deviceName.name,i,pcmDeviceInfo.pitchAlgorithms
                                                        ,pcmDeviceInfo.sampleRates,pcmDeviceInfo.sampleFormats,pcmDeviceInfo.sampleSizes);
            }
            else
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM device[%d] is not a capture device type",i);
                continue;
            }
        }
        retval=SHIMPcmDeviceConfigureParams(&pcmDeviceInfo,&pcmDeviceConfig);
        if(retval!=OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPcmDeviceConfigureParams failed with retval=%d",retval);
            status = OSW_NOT_OK;
            break;
        }

        retval=gPcmVtableV2.open(&pcmDeviceInfo.deviceName,&pcmHandler[i]);
        if(retval!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM open device failed with retval=%d",retval);
            status = OSW_NOT_OK;
            break;
        }
        else
        {

           USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," xpcm_open() is successful ");
        }


        retval=gPcmVtableV2.configure(pcmHandler[i],&pcmDeviceConfig);
        if(retval!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"configuration of PCM device[%d]failed with retval=%d",i,retval);
            status = OSW_NOT_OK;
            break;
        }
        else
        {

            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PCM device[%d] successfully configured",i);
        }

        retval=gPcmVtableV2.register_callback(pcmHandler[i],SHIM_Handle_PcmDataProcessing);
        if(retval!=0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_Handle_PcmDataProcessing callback registration failed with retval=%d",retval);
            status = OSW_NOT_OK;
            break;
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_Handle_PcmDataProcessing successfully registered for callback");
        }
        /*  structure added .To be handled in future when number of pcm_players are more than one*/
        gMicDev_no = dev_no;
     /* shimPcmData[i].pcmHandler=&pcmHandler[i];
            shimPcmData[i].dev_no= dev_no;
        shimPcmData[i].pcmplayer_no = 0;
            shimPcmData[i].used = true;

         */
    }/*end of FOR LOOP*/
    return status;
}
#endif

#ifdef SHIM_CONFIG_PANORAMA_HDD_SUPPORT

 uint32_t get_SMARTAttribute(uint8_t ui8AttributeID,XStoreSMARTAttribute  *attributeInfo)
{
    uint32_t raw_val;
    memset(&raw_val,0,sizeof(uint32_t));
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"attributeFlags: 0x%x ",(uint16_t)attributeInfo->attributeFlags);

    if((uint16_t)attributeInfo->attributeFlags & XSTORE_SMART_ATTR_FLAGS_PREFAILURE)
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Pre-fail ");

    if((uint16_t)attributeInfo->attributeFlags & XSTORE_SMART_ATTR_FLAGS_ONLINE)
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Online ");

    if((uint16_t)attributeInfo->attributeFlags & XSTORE_SMART_ATTR_FLAGS_ACTUALVALUE_VALID)
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Actual ");

    if((uint16_t)attributeInfo->attributeFlags & XSTORE_SMART_ATTR_FLAGS_NOT_SUPPORTED)
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Flag Not-Supported. ");


    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"normalisedValue: 0x%x i.e %d",(uint8_t)attributeInfo->normalisedValue,attributeInfo->normalisedValue);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"worstValue: 0x%x i.e %d",(uint8_t)attributeInfo->worstValue,attributeInfo->worstValue);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"threshold: 0x%x i.e %d",(uint8_t)attributeInfo->threshold,attributeInfo->threshold);
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"actualValue byte[5]:0x%x bytes[4]:0x%x bytes[3]:0x%x bytes[2]:0x%x bytes[1]:0x%x bytes[0]:0x%x", \
        (uint8_t)attributeInfo->actualValue[5],(uint8_t)attributeInfo->actualValue[4],(uint8_t)attributeInfo->actualValue[3], \
        (uint8_t)attributeInfo->actualValue[2],(uint8_t)attributeInfo->actualValue[1],(uint8_t)attributeInfo->actualValue[0]);
    if(ui8AttributeID == XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE)
    {
        raw_val = (uint32_t)  attributeInfo->actualValue[0] << 0 |    \
               (uint32_t)  attributeInfo->actualValue[1] << 8;
    }
    else
    {
        raw_val = (uint32_t)  attributeInfo->actualValue[0] << 0 |    \
            (uint32_t)  attributeInfo->actualValue[1] << 8 |    \
            (uint32_t)  attributeInfo->actualValue[2] << 16 |    \
            (uint32_t)  attributeInfo->actualValue[3] << 24 ;
         /*   (uint32_t)  attributeInfo->actualValue[4] << 32 |    \
            (uint32_t)  attributeInfo->actualValue[5] << 40;*/
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"actualValue: %llu",(uint32_t)raw_val);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return raw_val;
}





uint32_t SHIMGetSmartInfo(char *dev_name,COREDIAG_API_PARAM param)
{
    XStoreDeviceInfo myXStoreDeviceInfo;
    uint32_t ret_val=0;
    uint32_t features,ret;
    XStoreSMARTAttribute  attributeInfo;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(dev_name !=NULL)
    {
        xstore_get_features(&features);
        if(features & XSTORE_FEATURE_SMART_ATTRIBUTES)
        {
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"SMART Attributes is supported.");
        }
        else
        {
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"SMART Attributes is NOT supported.");
            return 0;
        }
        myXStoreDeviceInfo.device.name= malloc(NDS_MAX_DEV_LENGTH);
        strcpy(myXStoreDeviceInfo.device.name,dev_name);
        myXStoreDeviceInfo.device.name[strlen(dev_name)+1]='\0';

        myXStoreDeviceInfo.device.length= strlen(dev_name);
        switch(param)
        {
            case COREDIAG_API_PARAM_U_HDD_i_READ_ERROR_COUNT:
                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"**************** Read XSTORE_SMART_ATTRIBUTE_READ_ERRORS attribute ***********");
                ret = xstore_get_smart_attribute(&myXStoreDeviceInfo, XSTORE_SMART_ATTRIBUTE_READ_ERRORS, &attributeInfo);
                if(ret<0)
                {
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_READ_ERRORS) failed.");
                }
                else
                {
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_READ_ERRORS) success.");
#ifndef SHIM_HDD_CONVERT_THRS_ERRCNT
                    ret_val=get_SMARTAttribute(XSTORE_SMART_ATTRIBUTE_READ_ERRORS,&attributeInfo);
#else

                    if(attributeInfo.threshold > attributeInfo.worstValue)
                    {
                        ret_val += ((attributeInfo.threshold -attributeInfo.worstValue) * HDDErrorCountWorstMultiplier)/HDDErrorCountWorstDivisor;
                    }

                    if(attributeInfo.threshold > attributeInfo.normalisedValue)
                    {
                        ret_val += ((attributeInfo.threshold -attributeInfo.normalisedValue) * HDDErrorCountNormalMultipler)/HDDErrorCountNormalDivisor;
                    }
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"NormalisedValue  : %d ",attributeInfo.normalisedValue);
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"WorstValue       : %d ",attributeInfo.worstValue);
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Threshold        : %d ",attributeInfo.threshold);
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ret_val          : %d ",ret_val);
#endif
                }
            break;
            case COREDIAG_API_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"**************** Read XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS attribute ***********");
                ret = xstore_get_smart_attribute(&myXStoreDeviceInfo, XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS, &attributeInfo);
                if(ret<0)
                {
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS) failed.");
                }
                else
                {
                   USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS) success.");
                   ret_val=get_SMARTAttribute(XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS,&attributeInfo);

                }
                break;
            case COREDIAG_API_PARAM_I_HDD_i_TEMPERATURE:
                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"**************** Read XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE attribute ***********");
                ret = xstore_get_smart_attribute(&myXStoreDeviceInfo, XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE, &attributeInfo);
                if(ret<0)
                {
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE) failed.");
                }
                else
                {
                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xstore_get_smart_attribute(XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE) success.");
                    ret_val=get_SMARTAttribute(XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE,&attributeInfo);
                }
        }
    }
    else
    {
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Cannot match the device Name");
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return ret_val;
}
/*  ending SHIMGetSmartInfo */

HDI_STATUS SHIMGetHddPowerState(uint32_t *pow_State,int instance,char *dev_name)
{
    HDI_STATUS status = OK;
    int ret_val = 0;
    uint32_t powerState;
    XStoreDeviceInfo deviceInfo;
    deviceInfo.device.name= malloc(NDS_MAX_DEV_LENGTH);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    strcpy(deviceInfo.device.name,dev_name);
    deviceInfo.device.name[strlen(dev_name)+1]='\0';
    deviceInfo.device.length= strlen(dev_name);
     ret_val= xstore_get_device_info_by_num(0, &deviceInfo);
    if(ret_val==0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device info is got");
        ret_val= xstore_get_power_state(&deviceInfo.device, &powerState);
        if(ret_val==0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xstore_get_power_state SUCCESSFULY value is %x",powerState);
            *pow_State = powerState;
        }
        else
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_power_state FAILED");
            status = NOT_OK;
        }
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_device_info_by_num FAILED");
        status = NOT_OK;
    }
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}




#endif


#ifdef SHIM_USB_TUNER_SUPPORT
OSW_STATUS OSW_USBTunerConfig (  SHIM_DEV_INFO *pShim_dev_info )
{
    OSW_STATUS retvalue = OSW_OK;
    OSW_USB_DEV_TYPE vendClasstype = OSW_USB_DEV_TYPE_INVALID;
    int errvalue = 0,fd = -1;
    XUSBTunerDeviceName tunerdev;
    OSW_PNP_DEV_INFO *pnp_dev_info = NULL;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"pShim_dev_info %0x", pShim_dev_info );

    if ( NULL != pShim_dev_info )
    {
        pnp_dev_info = pShim_dev_info ->pnpDevInfo;

        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"pnp_dev_info:0x%x",pnp_dev_info);
        vendClasstype = pnp_dev_info ->bus.usb.usb_devtype;


        if ( OSW_USB_DEV_TYPE_TUNER == vendClasstype )
        {
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"tuner device supported vendor_id:%d product_id:%d",
                                            pnp_dev_info ->bus.usb.vendor_id,
                                            pnp_dev_info ->bus.usb.product_id);

            do
            {
                pnp_dev_info ->bus.usb.bIsSupported = TRUE;
                tunerdev .name = (char *)pnp_dev_info ->bus.usb.device_name;
                tunerdev .length = pnp_dev_info ->bus.usb.device_name_length;

                /*open the tuner device using the device name got from helper*/
                fd = xusb_tuner_open(tunerdev);

                if (  -1 != fd)
                {
                    uint32_t usbtunermodes = 0,modes = 0;
                    int slot;

                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_open success for %s fd:%d",pnp_dev_info ->bus.usb.device_name,fd);

                    errvalue = xusb_tuner_get_modes(fd,&usbtunermodes);

                    if ( -1 != errvalue )
                    {
                        uint32_t versions;


                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_get_modes success for %s usbtunermodes:%d",pnp_dev_info ->bus.usb.device_name,usbtunermodes);

                        /*Should convert the usb tuner modes to the CDI compatible to use further*/
                        modes = SHIM_ConvertUSBTunerModes(usbtunermodes);

                        slot = SHIM_GetFreeTunermapSlot((char *)pnp_dev_info ->bus.usb.device_name);

                        if ( -1 == slot )
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"Failed to get the tunermap slot for %s ",pnp_dev_info ->bus.usb.device_name );
                            retvalue = OSW_NOT_OK;
                            break;
                        }

                        if ( TRUE == SHIM_MapTunerInfo(fd, modes, slot,slot,(char *)pnp_dev_info ->bus.usb.device_name,TRUE) )
                        {
                            ++gTotalTuners;
                        }


                        errvalue = xusb_tuner_get_caps_ex_versions(fd,&versions);

                        if ( -1 != errvalue )
                        {
                            XUSBTunerCapsV0 capabilityv0;

                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_get_caps_ex_versions success for fd: %d versions:%u",fd,versions);
                            if (versions & XUSB_TUNER_CAP_V0)
                            {
                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_get_caps_ex_versions success for fd: %d version XUSB_TUNER_CAP_V0 supported",fd);
                                retvalue =OSW_OK;
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,LOG_ERROR,"XUSB_TUNER_CAP_V0 is not supported fd:%d",fd);
                                retvalue =OSW_NOT_OK;
                                break;
                            }

                            if ( OSW_OK == retvalue )
                            {
                                XUSBTunerCapsEx tunercapability;

                                uint32_t tempusbmodes;

                                tempusbmodes = usbtunermodes;

                                switch ( versions )
                                {
                                    case XUSB_TUNER_CAP_V0:
                                    {
                                        tunercapability .version = versions;
                                        tunercapability .capability = &capabilityv0;
                                        tunercapability .capabilitySize    = sizeof(XUSBTunerCapsV0);
                                        pShim_dev_info ->device_no = getDeviceNumber();
                                    }
                                    break;
                                    default:
                                    {
                                        USB_DBG(ALL_FEATURES,LOG_ERROR,"version:%d is not supported",versions);
                                    }
                                }


                                while ( 0 != tempusbmodes )
                                {
                                    switch ( tempusbmodes &  XUSB_TUNER_MODE_TER_DVB_T)
                                    {
                                        case XUSB_TUNER_MODE_TER_DVB_T:
                                        {
                                           /*Note: When including different versions this needs to be changed accordingly*/
                                            capabilityv0.mode = XUSB_TUNER_MODE_TER_DVB_T;
                                            tempusbmodes = tempusbmodes & (~XUSB_TUNER_MODE_TER_DVB_T);

                                            errvalue =  xusb_tuner_get_caps_ex ( fd, &tunercapability );
                                            if (-1 != errvalue )
                                            {
#ifdef SHIM_CONFIG_SIGNAL_SYMMETRY_CNR
                                                XUSBTunerCnrCaps tunercaps = { 0 };
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

                                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_get_caps_ex success for fd: %d version:%u mode:%u",fd,tunercapability .version,capabilityv0.mode);
                                                pnp_dev_info ->bus.usb.usb_devtype = OSW_USB_DEV_TYPE_TUNER;

                                                switch ( capabilityv0.mode )
                                                {
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
                                                    case XUSB_TUNER_MODE_TER_DVB_T:
                                                    {
                                                        int tunerslot = 0;

                                                        tunerslot = SHIM_GetTerrFESlotBydevname(pnp_dev_info ->bus.usb.device_name);



                                                        pnp_dev_info ->bus.usb.dev.tuner_info.usb_fe_type = OSW_USB_TERRESTRIAL_FE;
                                                        pnp_dev_info ->bus.usb.dev.tuner_info.min_freq = capabilityv0.u.dvbt.frequencyMin;
                                                        pnp_dev_info ->bus.usb.dev.tuner_info.max_freq = capabilityv0.u.dvbt.frequencyMax;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                                        pnp_dev_info ->bus.usb.dev.tuner_info.usb_fe_dev_no = tunerslot;
#else
                                                        pnp_dev_info ->bus.usb.dev.tuner_info.usb_fe_dev_no = slot;
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                                                        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG," min freq:%u max freq:%u tunerslot:%d",pnp_dev_info ->bus.usb.dev.tuner_info.min_freq,pnp_dev_info ->bus.usb.dev.tuner_info.max_freq,tunerslot);


                                                        /*Terrestrial information capabilities*/
                                                        gTERRFE[tunerslot].usbtuner_caps.mode = gTERRFE[tunerslot].modes;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.frequencyMin = capabilityv0.u.dvbt.frequencyMin;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.frequencyMax = capabilityv0.u.dvbt.frequencyMax;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.modulations.qam = capabilityv0.u.dvbt.modulations.qam;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.modulations.psk = capabilityv0.u.dvbt.modulations.psk;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.codeRates = capabilityv0.u.dvbt.codeRates;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.carrierLockTimeMax = capabilityv0.u.dvbt.carrierLockTimeMax;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.signalStrengthMin = capabilityv0.u.dvbt.signalStrengthMin;
                                                        gTERRFE[tunerslot].usbtuner_caps.u.dvbt.signalStrengthMax =    capabilityv0.u.dvbt.signalStrengthMax;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
                                                        errvalue =  xusb_tuner_get_cnr_caps(fd,&tunercaps);

                                                        if (  -1 != errvalue)
                                                        {
                                                            gTERRFE[tunerslot].usbtunerCnrCaps.cnrMin = tunercaps.cnrMin;
                                                            gTERRFE[tunerslot].usbtunerCnrCaps.cnrMax = tunercaps.cnrMax;
                                                            gTERRFE[tunerslot].usbtunerCnrCaps.cnrDelay = tunercaps.cnrDelay;
                                                            gTERRFE[tunerslot].usbtunerCnrCaps.cnrSteps = tunercaps.cnrSteps;
                                                        }
                                                        else
                                                        {
                                                            USB_DBG(ALL_FEATURES,LOG_ERROR," failed to get the cnr capabilities",fd,capabilityv0.mode);
                                                            retvalue = OSW_NOT_OK;
                                                            break;
                                                        }
#endif/*#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)*/

                                                        if ( OSW_OK == retvalue )
                                                        {
                                                            int bufflen;

                                                            sprintf(fifobuffer,"USBTUNER ADD %d %d",gTERRFE[tunerslot].fd,gTotalTuners);

                                                            bufflen =  strlen(fifobuffer);

                                                        /* Add to the poll table */
                                                            if(  bufflen > write(gtunerWriteFifoFd,fifobuffer,bufflen) )
                                                            {
                                                                USB_DBG(ALL_FEATURES,LOG_ERROR,"Write tuner fifo failed");
                                                            }

                                                            if(pShim_dev_info->bIsEventPosted == FALSE)
                                                            {
                                                               /*Once plugged in is sent the CORE will call set of api's to activate frontend,demuxroute and then tuner tune, it is assumed the
                                                                * that the tuner tune call will be made after the subcription of the lock/unlock events
                                                                */
                                                                if ( (retvalue = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED,pShim_dev_info ->device_no, pnp_dev_info)) == OK )
                                                                {

                                                                    pShim_dev_info->bIsEventPosted = TRUE;
                                                                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CORENotifyPnPDeviceInfo for usb tuner success");
                                                                }
                                                                else
                                                                {
                                                                    USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CORENotifyPnPDeviceInfo for usb tuner failed");
                                                                }
                                                            }
                                                            else
                                                            {
                                                                USB_DBG(ALL_FEATURES,LOG_WARNING,"This event is already posted for the device (%s)",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                                                            }
                                                        }
                                                    }
                                                    break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                                                    default:
                                                    {
                                                        USB_DBG(ALL_FEATURES,LOG_ERROR," tuner mode is not valid for fd:%d mode:%d",fd,capabilityv0.mode);
                                                        retvalue = OSW_NOT_OK;
                                                    }
                                                }
                                            }
                                            else
                                            {
                                                USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_get_caps_ex failed for fd:%d version:%u",fd,tunercapability .version);
                                            }
                                        }
                                        break;

                                        /*The same cases for satellite and cable should be done here */
                                        /*case XUSB_TUNER_MODE_SAT:*/
                                        default:
                                        {
                                            USB_DBG(ALL_FEATURES,LOG_ERROR,"usb tuner modes not supported %u",usbtunermodes);
                                        }
                                    }
                                }
                            }

                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_get_caps_ex_versions failed for fd:%d errno:%d",fd,errno);
                        }
                    }
                    else
                    {
                        USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_get_modes failed for %s fd:%d errno:%d",pnp_dev_info ->bus.usb.device_name,fd,errno);
                    }
                }
                else
                {
                    USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_open failed for %s errno:%d",pnp_dev_info ->bus.usb.device_name,errno);
                    retvalue = OSW_NOT_OK;
                }
            }while (FALSE);

            /*TODO: Error handling when the above api's failed*/
            if ( OSW_OK !=  retvalue )
            {
                if ( -1 != fd )
                {
                    xusb_tuner_close(fd);
                }

                USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_close  for %s fd:%d",pnp_dev_info ->bus.usb.device_name,fd);
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,LOG_ERROR,"Inserted tuner device is not supported vendor_id:%d product_id:%d",
                                            pnp_dev_info ->bus.usb.vendor_id,
                                            pnp_dev_info ->bus.usb.product_id);

            pnp_dev_info ->bus.usb.bIsSupported = FALSE;
        }

    }
    else
    {
        USB_DBG(ALL_FEATURES,LOG_ERROR,"pShim_dev_info is NULL");
        retvalue = OSW_NOT_OK;
    }
    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"vendClasstype :%d retvalue:%d",vendClasstype,retvalue );

    return retvalue;
}


uint32_t SHIM_ConvertUSBTunerModes ( uint32_t usbtunermodes )
{
    uint32_t   convmodes = 0;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"usbtunermodes %u", usbtunermodes );

    while ( 0 != usbtunermodes )
    {
        switch ( usbtunermodes &  XUSB_TUNER_MODE_TER_DVB_T)
        {
            case XUSB_TUNER_MODE_TER_DVB_T:
            {
                convmodes |= TUNER_MODE_TER_DVB_T;
                usbtunermodes = usbtunermodes & (~XUSB_TUNER_MODE_TER_DVB_T);
            }
            break;

            default:
            {
                 USB_DBG(ALL_FEATURES,LOG_ERROR,"usb tuner modes not supported %u",usbtunermodes);
            }
        }
    }

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"convmodes %u",convmodes );
    return convmodes;
}


HDI_STATUS   SHIM_HandleUSBTunerPlug ( XHotplugEvent *photplug_event )
{
    SHIM_DEV_INFO *pShim_dev_info = NULL;
    OSW_PNP_DEV_INFO *pnp_dev_info = NULL;
    int result;
    HDI_STATUS hdistatus = OK;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"hdistatus:%d",hdistatus);

    /*TODO: This api should be removed if the device name is given on the hotplug from the helper*/
    pShim_dev_info = SHIMgetVendorSpecificDeviceFromList(OSW_USB_DEV_TYPE_TUNER);

    if(pShim_dev_info != NULL)
    {
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Got hotplug event for XHOTPLUG_DEVICE_TYPE_TUNER. ");


        /* Once the device is binded we will get updated device name from hotplug_event.
          which should be updated in the device list. this may required to remove the
          device from list when the device is unplugged.

          firstly usb device is received after binded for the usb device (usbDevInfo.device)
          here we will get the updated device name after binding with the driver(hotplug_event.device.name)
        */
        if (FALSE == SHIMupdateDeviceToList(photplug_event ->device.name, pShim_dev_info))
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"updated device name(%s) is not added into the list", photplug_event ->device.name);
        }


        pnp_dev_info = pShim_dev_info->pnpDevInfo;
        result = FormCoreUSBTunerEvent(&(photplug_event ->device), pnp_dev_info);
        if (result != OSW_OK)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FormCoreUSBNetworkEvent failed");
            freeShimDevInfo(pShim_dev_info);
            return NOT_OK;
        }

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"bus type: Name %d.  ",pnp_dev_info->bus_type);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Dev type: Name %d.  ",pnp_dev_info->bus.usb.usb_devtype);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device: Name %s.  ",pnp_dev_info->bus.usb.device_name);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.  sub_class,pnp_dev_info->bus.usb.protocol);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %#X, Product ID: %#X, SerialNo: %s ",pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");

        if ( OSW_OK == OSW_USBTunerConfig(pShim_dev_info) )
        {
            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"OSW_USBTunerConfig succeeded for %s",photplug_event ->device);
        }
        else
        {
            USB_DBG(ALL_FEATURES,LOG_ERROR,"OSW_USBTunerConfig failed for %s",photplug_event ->device.name);
            hdistatus = NOT_OK;
        }
    }
    else
    {
        /* got Network event without prior USB event */
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Got USB-Tuner Plugged event but no pShim_dev_info in the list ");
        hdistatus = NOT_OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

    return hdistatus;
}

HDI_STATUS  SHIM_HandleUsbTunerUnplug( XHotplugEvent *photplug_event )
{
    char devname[NDS_MAX_DEV_LENGTH];
    SHIM_DEV_INFO *pShim_dev_info = NULL;
    OSW_STATUS result = OSW_OK;
    HDI_STATUS reval = OK;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"photplug_event 0x%x",photplug_event);


    pShim_dev_info = SHIMgetDeviceFromList(photplug_event ->device.name);
    if(pShim_dev_info == NULL)
    {
        USB_DBG(ALL_FEATURES,LOG_ERROR,"Device : %s not found in the list",photplug_event ->device.name);
        result =  OSW_NOT_OK;
    }
    else if (pShim_dev_info->bIsEventPosted == FALSE)
    {
        USB_DBG(ALL_FEATURES,LOG_ERROR,"Device : %s plugged in event was not posted. So NOT posting unplugged event.",photplug_event ->device.name);
        result = SHIMremoveDeviceFromList(photplug_event ->device.name);
        if(result == OSW_NOT_OK)
        {
            USB_DBG(ALL_FEATURES,LOG_ERROR,"SHIMremoveDeviceFromList failed");
        }
    }
    else
    {
        int         mapslot,slot,fd;
        uint32_t     tempusbmodes;
        RF_FRONT_ENDS front_end;

        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"-------------------------------------------------------------------------------\r\n");
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"HOT-UNPLUG EVENT:: TUNER device Removed: Name %s.",photplug_event ->device.name);
        USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"-------------------------------------------------------------------------------\r\n");

        mapslot = SHIM_GetTypeMapSlotBydevname ( photplug_event ->device.name );

        fd = SHIM_GetFDByMapSlot(mapslot);

        slot =  SHIM_GetTerrFESlotBydevname(photplug_event ->device.name);

        switch (pShim_dev_info ->pnpDevInfo ->bus.usb.dev.tuner_info.usb_fe_type  )
        {
            case OSW_USB_TERRESTRIAL_FE:
            {
                int tempcount;

                front_end = TERRESTRIAL;

                if ( TRUE == gTERRFE[slot].in_use )
                {
                    /*Deactive all the xconnections here so that when CORE calls just the error will be returned anyway*/
                    for ( tempcount = 0; tempcount < gTERRFE[slot].num_shares; ++tempcount)
                    {
                        reval = StopDecoders(gTERRFE[slot].xconnection[tempcount]);
                        if ( OK != reval )
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"StopDecoders for xconn:%lu failed",gTERRFE[slot].xconnection[tempcount]);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"StopDecoders for xconn:%lu success",gTERRFE[slot].xconnection[tempcount]);
                        }

                        reval = COREResolveXconnectionXt(gTERRFE[slot].xconnection[tempcount], &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
                        if(reval != OK)
                        {
                            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u", reval);
                            return NOT_OK;
                        }

                        if(x_cons_type == CDT_FILE)
                        {
                            reval = shim_deallocate_record_device(gTERRFE[slot].vdemux_no[tempcount]);
                            if ( OK != reval )
                            {
                                USB_DBG(ALL_FEATURES,LOG_ERROR,"shim_deallocate_record_device for vdemux_no:%d failed",gTERRFE[slot].vdemux_no[tempcount]);
                            }
                            else
                            {
                                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_deallocate_record_device for vdemux_no:%d success",gTERRFE[slot].vdemux_no[tempcount]);
                            }
                        }

                        reval = SHIMDemuxUnrouteXt(gTERRFE[slot].vdemux_no[tempcount],gTERRFE[slot].xconnection[tempcount]);
                        if ( OK != reval )
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"SHIMDemuxUnrouteXt for vdemux_no:%d failed",gTERRFE[slot].vdemux_no[tempcount]);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"SHIMDemuxUnrouteXt for vdemux_no:%d success",gTERRFE[slot].vdemux_no[tempcount]);
                        }

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        device_no = SHIM_GetTunerIndex(slot, TERRESTRIAL);
#else
                        device_no = slot;
#endif

                        reval = SHIMDeactivateRfFrontEndXt(gTERRFE[slot].xconnection[tempcount], front_end, device_no);
                        if ( OK != reval )
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"SHIMDeactivateRfFrontEndXt failed slot=%d ",device_no);
                        }
                    }
                }
            }
            break;

            default:
            {
                USB_DBG(ALL_FEATURES,LOG_ERROR,"Invalid FE type");
            }
        }

        SHIM_FreeTunerMapBySlot(mapslot);
        SHIM_FreeTerrFEBySlot(slot);


        --gTotalTuners;
        result = xusb_tuner_get_modes(fd,&tempusbmodes);

        if ( -1 != result )
        {
            while ( 0 != tempusbmodes )
            {
                switch ( tempusbmodes &  XUSB_TUNER_MODE_TER_DVB_T)
                {
                    case XUSB_TUNER_MODE_TER_DVB_T:
                    {
                        tempusbmodes = tempusbmodes & (~XUSB_TUNER_MODE_TER_DVB_T);

                        --gTotalTerrestrialTuners;

                        sprintf(fifobuffer,"USBTUNER REMOVE %d %lu",fd,gTotalTuners);

                        /* Add to the poll table */
                        write(gtunerWriteFifoFd,fifobuffer,strlen(fifobuffer));

                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"dev type :%d ",pShim_dev_info->pnpDevInfo->bus.usb.usb_devtype);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"bus type %d.  ",pShim_dev_info->pnpDevInfo->bus_type);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Device: Name %s.  ",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Device: Name %s.  ",pShim_dev_info->pnpDevInfo->bus.usb.device_name);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %u, deviceSubClass = %u, protocol = %u ",pShim_dev_info->pnpDevInfo->bus.usb.device_class,pShim_dev_info->pnpDevInfo->bus.usb.sub_class,pShim_dev_info->pnpDevInfo->bus.usb.protocol);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Vendor ID: %#X, Product ID: %#X, SerialNo: %s ",pShim_dev_info->pnpDevInfo->bus.usb.vendor_id,pShim_dev_info->pnpDevInfo->bus.usb.product_id,pShim_dev_info->pnpDevInfo->bus.usb.serial_number);
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"====================================================================");


                        result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_UNPLUGGED, pShim_dev_info->device_no, pShim_dev_info->pnpDevInfo);
                        if(result == OSW_NOT_OK)
                        {
                            USB_DBG(ALL_FEATURES,LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                        }
                        else
                        {
                            USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CORENotifyPnPDeviceInfo success");
                        }
                    }
                    break;

                    default:
                    {
                        USB_DBG(ALL_FEATURES,LOG_ERROR," tuner mode is not valid for fd:%d mode:%d",fd,tempusbmodes);
                        result = OSW_NOT_OK;
                    }
                }
            }

            /*All the resources acquired and memory mapping ralted to the usb tuner has been freed before this tuner close*/
            if ( xusb_tuner_close(fd) != 0 )
            {
                USB_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_close failed fd:%d",fd);
                result = OSW_NOT_OK;
            }
            else
            {
                USB_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_close success fd:%d",fd);
            }
        }
        else
        {
            USB_DBG(ALL_FEATURES,LOG_ERROR,"failed to get the usb tuner modes on unplug");
            result = OSW_NOT_OK;
        }
    }

    result = SHIMremoveDeviceFromList(photplug_event ->device.name);
    if(result == OSW_NOT_OK)
    {
        USB_DBG(ALL_FEATURES,LOG_ERROR,"SHIMremoveDeviceFromList failed");
    }

    if(result == OSW_NOT_OK)
    {
        reval = NOT_OK;
    }
    else
    {
        reval = OK;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"reval %d",reval);

    return reval;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
/******************************************************************************
 * Function     :  SHIM_OSW_PNP_OpenFifo
 * Description :  This API setup the PNP Fifo
 * Inputs        :  Filename, read_fd, and write_fd
 * Ouputs       :  HDI Status
 * Returns      :  0 on Success  -1 on Failure
 ******************************************************************************/
static int  SHIM_OSW_PNP_OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int iRValue=-1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "PNP OpenFifo filename = %s", filename);

    iRValue    = mkfifo((char *)filename, S_IRWXU);
    *read_fd  = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open((char*)filename, O_WRONLY);

    unlink((char*)filename);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT, "Status:%d",iRValue);

    return iRValue;
}

/******************************************************************************
 * Function     :  SHIM_OSW_PNP_ReadFifo
 * Description :  This API Read the PNP Information
 * Inputs        :  PNP FiFo buffer to read the info
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_OSW_PNP_ReadFifo ( char acPNP_Fifo_buf[ ] )
{
    HDI_STATUS HDIStatus=NOT_OK;
    int                iRetVal = -1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = read (f_PNPFifoReadFd, acPNP_Fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

    if (iRetVal > 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes read, Data: < %s >", iRetVal, acPNP_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;
}

/******************************************************************************
 * Function     :  SHIM_OSW_PNP_WriteFifo
 * Description :  This API Write the PNP Information
 * Inputs        :  PNP FiFo buffer to write the FiFo
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_OSW_PNP_WriteFifo (char acPNP_Fifo_buf[])
{
    HDI_STATUS HDIStatus=NOT_OK;
    int                iRetVal = -1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = write (f_PNPFifoWriteFd, acPNP_Fifo_buf, strlen(acPNP_Fifo_buf));

    if (iRetVal > 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes written, Data: < %s >", iRetVal, acPNP_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;
}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

#ifdef SHIM_GENIE_TOOL_SUPPORT

HDI_STATUS SHIM_OSW_PNP_Trigger_USBPendingEvents(Void)
{
   OSW_PNP_DEV_INFO *pnp_dev_info = NULL;
   SHIM_DEV_INFO *pShim_dev_info = NULL;
   OSW_STATUS result;
   while(TRUE)
   {
        pShim_dev_info = SHIMgetUnPostedDeviceInfo();
        if(pShim_dev_info == NULL)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMgetUnPostedDeviceInfo returned NULL");
            break;
        }
        else
        {
            pnp_dev_info = pShim_dev_info->pnpDevInfo;
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usb_devtype[%d] Vendor ID: %#x, Product ID: %#x, SerialNo: %s ",
                pnp_dev_info->bus.usb.usb_devtype, pnp_dev_info->bus.usb.vendor_id,pnp_dev_info->bus.usb.product_id,pnp_dev_info->bus.usb.serial_number);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceClass = %#x, deviceSubClass = %#x, protocol = %#x",
                pnp_dev_info->bus.usb.device_class,pnp_dev_info->bus.usb.sub_class,pnp_dev_info->bus.usb.protocol);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Speed = %d ",pnp_dev_info->bus.usb.busSpeed);
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"-------------------------------------------------------------------------------\r\n");

            pShim_dev_info->device_no = getDeviceNumber();

#ifdef SHIM_CONFIG_TOTAL_STORAGE_DEVICES
            if ((pnp_dev_info->bus.usb.device_class == USB_MSD_DEVICE_CLASS) || \
                (pnp_dev_info->bus.usb.device_class == USB_WMS_DEVICE_CLASS && pnp_dev_info->bus.usb.sub_class != 0x02 && pnp_dev_info->bus.usb.protocol != 0x01))
            {
                if(gNotifiedStorageDevicesCount >= gMaxStorageDevices)
                {
                    pShim_dev_info->bIsValidDevice = FALSE;
                    pShim_dev_info->bIsEventPosted = FALSE;
                    USB_DBG(ALL_FEATURES,LOG_ERROR,"Not notifying the as count has reached the max value :%d",gMaxStorageDevices);
                }
            }

            if(gNotifiedStorageDevicesCount < gMaxStorageDevices)
#endif
            {

                result = CORENotifyPnPDeviceInfo(OSW_PNP_DEV_PLUGGED, pShim_dev_info->device_no, pnp_dev_info);
                if(result != OSW_OK)
                {
                    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORENotifyPnPDeviceInfo failed with error %d",result);
                }
                else
                {
                    if ((pnp_dev_info->bus.usb.device_class == USB_MSD_DEVICE_CLASS) || \
                        (pnp_dev_info->bus.usb.device_class == USB_WMS_DEVICE_CLASS && pnp_dev_info->bus.usb.sub_class != 0x02 && pnp_dev_info->bus.usb.protocol != 0x01))
                    {
                        ++gNotifiedStorageDevicesCount;
                        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"gNotifiedStorageDevicesCount %d", gNotifiedStorageDevicesCount);
                    }
                    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CORENotifyPnPDeviceInfo success. USB info posted to core.");
                }

                pShim_dev_info->bIsEventPosted = TRUE;
            }
        }
    }
}
#endif
#endif /*defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)*/

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined (SHIM_CONFIG_WIFI_SUPPORT)
UBYTE SHIM_GetSlotToUpdateWifiDevInfo(UBYTE device_number)
{
    UBYTE wifi_dev_index = 0;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"device_number = %d", device_number);

    for(wifi_dev_index = 0;wifi_dev_index < MAX_NUM_WIFI_DEVICES;wifi_dev_index++)
    {
        if(gWifi.wifi_dev_info[wifi_dev_index].device_no == device_number)
        {
            break;
        }
    }

    if(MAX_NUM_WIFI_DEVICES == wifi_dev_index)
    {
        wifi_dev_index = INVALID_WIFI_DEVICE_INDEX;
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"wifi_dev_index = %d", wifi_dev_index);

    return wifi_dev_index;
}

void SHIM_InitWifiDevNum(UBYTE dev_no, BOOLEAN init_with_inc_idx)
{
    UBYTE wifi_dev_index = 0;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Entry dev_no[%d], withDefaultNum[%d]",dev_no, init_with_inc_idx);

    if(TRUE == init_with_inc_idx)
    {
        for(wifi_dev_index = 0;wifi_dev_index < MAX_NUM_WIFI_DEVICES;wifi_dev_index++)
        {
            gWifi.wifi_dev_info[wifi_dev_index].device_no = dev_no + wifi_dev_index;
        }
    }
    else
    {
        for(wifi_dev_index = 0;wifi_dev_index < MAX_NUM_WIFI_DEVICES;wifi_dev_index++)
        {
            gWifi.wifi_dev_info[wifi_dev_index].device_no = dev_no;
        }
    }

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"EXIT");
}

void SHIM_InitialiseWifiDevInfo(void)
{
    UBYTE wifi_dev_index = 0;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    for(wifi_dev_index = 0;wifi_dev_index < MAX_NUM_WIFI_DEVICES;wifi_dev_index++)
    {
        memset(&gWifi.wifi_dev_info[wifi_dev_index], 0, sizeof(OSW_WIFI_DEVICE_GENERAL_INFO));
    }
    #ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
        gWifi.scan_requested = FALSE;
        gWifi.num_scan_entries = 0;
    #endif

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"EXIT");
}

UBYTE SHIM_GetWfiDevIndexByDevName(XWifiIfName wifi_dev_name)
{
    UBYTE index_x = 0;

    USB_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Entry wifi_dev_name[%s]", wifi_dev_name);

    for(index_x = 0;index_x < MAX_NUM_WIFI_DEVICES;index_x++)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"index %d has name: < %s >", index_x, gWifi.wifi_dev_info[index_x].wifi_interface_name);
        if((NULL != gWifi.wifi_dev_info[index_x].wifi_interface_name) && (0 == strcmp(wifi_dev_name, gWifi.wifi_dev_info[index_x].wifi_interface_name)))
        {
            break;
        }
    }
    if(MAX_NUM_WIFI_DEVICES == index_x)
    {
        index_x = INVALID_WIFI_DEVICE_INDEX;
    }
    USB_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"EXIT index_x[%d]", index_x);

    return index_x;
}
#endif

