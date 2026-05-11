/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : res_mang.c
*  Author              : D.White
*  Originated          :
*
*  Description         :  Implements managment of the resources such as -
*                         front end, demux, decoder, file
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.54  $$Author:   dharmendrap  $$Date:   Jul 06 2007 15:47:12  $
*
******************************************************************************/

/* ANSI includes */
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

#include <string.h>        /* to use memcpy */
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <errno.h>
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

/* General includes */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hdiusb.h"
#include "hdiusrio.h"
#include "device.h"
#include "hdiipstr.h"
#include "hx_vcr.h"
#include "hdisectn.h"

#ifdef ENABLE_MR_DVR_CLIENT
#include "hdishim_pvr.h"
#endif

#ifdef CDI
#include "shimip.h"
#include "osw_iface.h"
#include "osw_ether.h"
#include "osw_pnp.h"
#include "hdishim_demux.h"
#include "hdishim_av.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
#include "apiplay.h"
#endif
#include "apixdbg.h"
#include "apidev.h"
#include "apievent.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"


/* Intermodule includes*/
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#endif
#include "ipevent.h"
#include "tv_core.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "tv_core.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "dvb.h"
#include "pes.h"
#include "svmevent.h"
#include "svmip.h"
#include "pfm.h"
#include "coretask.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "drv_adapt.h"
#include "svmhybrid.h"
#include "apirtc.h"

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "netutils.h"
#include "apiofs.h"
#include "apibridge.h"
#include "hmc_nwmgr.h"
#include "apihmcnwmgr.h"
#endif

#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
#include "play.h"
#endif

#if (defined(ENABLE_JUNGO_USB_SUPPORT))
#include "uw_osw_pnp.h"
#endif
#ifdef ENABLE_BLUETOOTH_SUPPORT
#include "btmanager.h"
#endif/*ENABLE_BLUETOOTH_SUPPORT*/

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_WIFI_SUPPORT)
#include "osw_ether.h"
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_WIFI_SUPPORT */

#include "private_data.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmcmpnt.h"
#include "svmerrs.h"
#include "fro_prod.h"
#include "dec_cons.h"
#include "file_hdl.h"
#include "null_con.h"
#ifdef ENABLE_MEDIA_GATEWAY
#include "network_cons.h"
#endif

#include "svmdiags.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "svmmain.h"
#include "nwf_prod.h"
#include "nwplbsi.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#include "osw_wifi.h"
#include "mwusbif_wifi.h"
#endif /* ENABLE_WIFI_SUPPORT */
#include "context.h"
#ifdef ENABLE_NWFILE_PLAYBACK
#include "nwctrl.h"
#endif /*ENABLE_NWFILE_PLAYBACK*/
#include "svmdrm.h"
#include "null_cons_desc.h"
#include "dummy_cons.h"

#ifdef ENABLE_SECURE_DATA
#include "ap_mw_client_event.h"
#endif

#define AUDIO_DECODER_INDEX 0
#define VIDEO_DECODER_INDEX 1

/*lint +e19 +e10 +e612 +e49 +e601 +e652 +e129 +e132 +e101 +e132 +e652*/
static BOOLEAN f_file_consumer = FALSE;
static BOOLEAN f_null_consumer = FALSE;

static BOOLEAN f_post_pnp_event_to_app = FALSE;
static BOOLEAN f_last_plug_event_posted_to_app = FALSE;
void CheckAndNotifyPNPDeviceStatusToApp(void);

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined(ENABLE_WIFI_SUPPORT) || defined(ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
#define CAPACITY_IN_GB 63
/*CQ 966971: Hot plugin support for  ESATA device*/
/*making the structure generic for any device*/
typedef struct tag_core_pnp_device_event_notify
{
    PNP_DEVICE_INFO_EX *pnp_device_info;    /* structure of plug & play device information */
    PNP_DEVICE_ACTION  event;                /* device action */
} CORE_PNP_DEVICE_EVENT_NOTIFY;

typedef struct _xtv_pnp_device_info
{
    XCONMGR_MESSAGE msg;
    BOOLEAN used;
}CORE_XCONMGR_MESSAGE;

#endif /*ENABLE_USB_XTVLITE_SUPPORT || ENABLE_WIFI_SUPPORT*/

#ifdef ENABLE_USB_FRONTEND_SUPPORT
extern STATUS ConvertAPIFrontEndModeToCoreMode(PNP_TUNER_MODE api_fe_mode,ULONG *core_fe_mode);
static UBYTE CalculateIndexToRFArray(ULONG sub_dev_type,
                                        UBYTE device_number );
static void UpdateNumberOfTuners(ULONG event, ULONG sub_dev_type, UBYTE idx);
static ULONG GetNumberOfFrontendOfType(ULONG sub_dev_type);
static void AddAllExternalProducersInDemuxLink( XC_DEMUX * pdemux);
#endif

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
static BOOLEAN f_post_pnp_event_to_xtv = FALSE;
static BOOLEAN f_last_plug_event_posted_to_xtv = FALSE;
static CORE_XCONMGR_MESSAGE g_xtv_pnp_device_info[MAX_NUMBER_OF_PNPDEVICES];
static XCONMGR_EXTRAINFO g_xtv_pnp_extra_device_info[MAX_NUMBER_OF_PNPDEVICES];
/*CQ 966971: Hot plugin support for  ESATA device*/
static void PostEventToXTV(CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification);
#endif /*ENABLE_USB_XTVLITE_SUPPORT*/

static UBYTE gPnPInitialized;
/* CQ: ULive01953592 */
static PNP_DEVICE_STATE f_pnp_device_state[MAX_NUMBER_OF_PNPDEVICES] = {0};
static PNP_DEVICE_INFO_EX gpnp_device_info[MAX_NUMBER_OF_PNPDEVICES];

#ifdef ENABLE_BLUETOOTH_SUPPORT
static BOOLEAN f_notify_bluetooth = FALSE;
#endif /*ENABLE_BLUETOOTH_SUPPORT*/

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
static PNP_PARTITION_INFO f_partition_info[PNP_MAX_NUMBER_OF_PARTITIONS_FOR_MEDIA_DEVICES] = {0};
static BOOLEAN f_xconmgr_initialised = FALSE;
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
ULONG f_umount_retry_timer_id = API_TIMER_ID_INVALID;
ULONG f_umount_retry_timer_delay = 5000;
static void CoreUnmountRetryCallback(ULONG timer_id, TAG user_data);
#endif
#ifdef CDI
extern UBYTE memory_manager_ram[];
static UBYTE* f_demux_group_cache_ptr;
#endif

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
#define USB_ETHERNET_DEVICE (0xFF)
static UBYTE f_usb_eth_dev_name[MAX_DEVICE_NAME_LEN];
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */

#ifdef ENABLE_USBCAM_SUPPORT
static BOOLEAN f_usbcam_presence = FALSE;
#endif
static void UpdateDemuxLinksForNullConsumers(void);
static void AddNullConsumersInDemuxLink(XC_DEMUX * pdemux);
#if (defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_SYNC_AND_GO))
extern STATUS PLBFileSetPosition(XCONNECTION xconn, ULONG position_milli,XPOSITION_OFFSET offset);
#endif
extern XFRONTEND_TYPE GetXTVTunerTypeFromCoreType(UBYTE core_desc_tag);
/*******************************************************************************
*        LOCAL LABELS AND VARIABLES
*******************************************************************************/

/* Bit field values for LNB control*/
#define XC_LNB_VOLTAGE        1
#define XC_LNB_CURRENT        2
#define XC_LNB_PULSE          4
#define XC_NUM_MEM_FRONTEND   1

/* Bit field values for Frontend */
#define XC_FRONTEND_SATELLITE    1
#define XC_FRONTEND_CABLE        2
#define XC_FRONTEND_DTT        4

/* Max number of NULL-consumers */
#define XC_MAX_NUM_NULL_CONSUMERS    CORE_MAX_NUM_DEMUX

#define INVALID_PCR_PID     0

/* GET - IP  CQ1134276 */
#define NO_DEVICE_PRESENT 0

#define NUM_AV_COMPONENTS 2

/*Variable with frontend bit-fields set if tuner count set by Engine*/
UBYTE  xc_app_set_num_tuners=0;

/* The number of front ends in the system */
ULONG xc_num_sat_frontends = 0;
ULONG xc_num_cable_frontends = 0;
ULONG xc_num_dtt_frontends = 0;



/*** CQ855711 ***/
/* The number of front ends used by core which will be same
   as of system unless set by Application */
ULONG xc_core_num_sat_frontends;
ULONG xc_core_num_cable_frontends;
ULONG xc_core_num_dtt_frontends;
ULONG xc_core_num_nwf_frontends;
/* GET - IP  CQ1134276 */
ULONG xc_core_num_ip_frontends;

ULONG xc_core_num_connected_sat_frontends = 0; /*number of connected (internal and external) satellite frontends*/
ULONG xc_core_num_connected_cable_frontends = 0 ; /*number of connected (internal and external) cable frontends*/
ULONG xc_core_num_connected_dtt_frontends = 0 ; /*number of connected (internal and external) terrestrial frontends*/

/* The number of demuxes in the system (must not be greater than XC_MAX_NUM_DEMUXES)*/
DEVICE_NO xc_num_demuxes;
DEVICE_NO xc_num_demux_groups;

/* The number of decoders in the system (must not be greater than XC_MAX_NUM_CONSUMERS)*/
ULONG xc_num_decoders;

/* For storing details of front ends*/
XC_FRONTEND_PRODUCER xc_rf_frontends[CORE_MAX_NUM_RF_FE];
XC_IPFE_PRODUCER xc_ip_frontends[CORE_MAX_NUM_NW_FE];
XC_NWFILE_PRODUCER xc_mem_frontends[CORE_MAX_NUM_NW_FE];

/* For storing details of demuxes*/
XC_DEMUX xc_demuxes[XC_MAX_NUM_DEMUXES];

/* For storing details of decoders*/
XC_DECODER_CONSUMER xc_decoders[CORE_MAX_NUM_DECODERS];

/* For storing details of playback files */
XC_FILE_CONSUMER xc_record_files[XC_MAX_NUM_RECORD_FILES];

/* For storing details of recording files */
XC_FILE_PRODUCER xc_play_files[XC_MAX_NUM_PLAY_FILES];

#ifdef ENABLE_MEDIA_GATEWAY
/* For storing details of network consumers */
XC_NETWORK_CONSUMER xc_network_consumers[XC_MAX_NUM_NETWORK_CONSUMERS];
#endif /* ENABLE_MEDIA_GATEWAY */

/* For storing details of NULL-consumer */
XC_NULL_CONSUMER xc_null_consumers[XC_MAX_NUM_NULL_CONSUMERS];

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
/* For storing details of PESFILTER_CONSUMER used in XCONNTYPE_LDAI_SCD */
XC_NULL_CONSUMER xc_pesfilter_consumers[XC_MAX_PESFILTER_CONSUMERS];
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/* For storing details of Dummy-consumer */
#ifdef ENABLE_SYNC_AND_GO
XC_CONSUMER xc_dummy_consumers[XC_MAX_NUM_DUMMY_CONSUMER];
#endif /* ENABLE_SYNC_AND_GO */
/* Producer function pointers */
PRODUCER_CLASS rf_class = {0};
PRODUCER_CLASS file_prod_class = {0};
PRODUCER_CLASS nwf_class = {0};
PRODUCER_CLASS ip_class = {0};

/* Consumer function pointers */
CONSUMER_CLASS dec_cons_class = {0};
CONSUMER_CLASS file_cons_class = {0};
CONSUMER_CLASS null_cons_class = {0};
CONSUMER_CLASS trans_cons_class = {0};
CONSUMER_CLASS dummy_cons_class = {0};
#ifdef ENABLE_MEDIA_GATEWAY
CONSUMER_CLASS network_cons_class = {0};
#endif /* ENABLE_MEDIA_GATEWAY */

/* Demux function pointers */
DEMUX_CLASS dmx_class = {0};


typedef enum tagHdiPnPSubDevType
{
    HDI_CDC,                          /*CDC class device.*/
    HDI_MASS,                         /*mass storage device like pen drive, USB hard disk */
    HDI_WIFI,                         /*Wifi device*/
    HDI_HID                           /*Human interface device like mouse,joystick*/
}HDI_PNP_SUB_DEVICE_TYPE;

typedef enum tagHdiPnPDevType
{
    HDI_USB
}HDI_PNP_DEVICE_TYPE;


static RESOURCE_STATE f_av_decoder_matrix[CORE_MAX_NUM_DECODERS][NUM_AV_COMPONENTS];


#ifdef ENABLE_JUNGO_USB_SUPPORT
static BOOLEAN USBDriverSupported = FALSE;
#endif
/*******************************************************************************
 *        LOCAL FUNCTIONS PROTOTYPES
 *******************************************************************************/
static STATUS XCGetAvailableDecoder(DEVICE_NO *device_no, DECODER_TYPE decoder_type);
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
static BOOLEAN CheckDecoderCapabilty(UBYTE decoder_no, DECODER_TYPE decoder_type);
#endif/* ENABLE_DECODER_SELECTION_SUPPORT */
static STATUS XCGetAudioVideoDecoders(CONTEXT_ID context_id,DECODER_CONTEXT *dec_context, DECODER_TYPE decoder_type);
static void XCSetDecoderMatrix(DEVICE_NO decoder_no, ULONG capability);
static STATUS FindFreeSlotIndex(CORE_DEVICE_CLASS **device_array, ULONG limit, USHORT *dev_slot);
void XCSetContextAVComponentEnable(CONTEXT_ID context_id);


void XCGetServiceRefFromXLocator(const XLOCATOR *src_cfg, SERVICE_REF *new_service_ref);

void XCLoadXLocatorInConsumer(XC_CONSUMER *pcons, const XLOCATOR *dest_cfg);
STATUS ConvertCoreToHdiDeviceName(DEVICE_NAME device_name, HDI_DEVICE_NAME *hdi_device_name);

#ifdef ENABLE_USB_FRONTEND_SUPPORT
static PNP_TUNER_MODE GetCoreUSBTunerMode(OSW_USB_FRONTEND_TYPE usb_tuner_type, UBYTE tuner_num);
static FRONTEND_TYPE GetCoreUSBTunerType(OSW_USB_FRONTEND_TYPE usb_tuner_type);
static STATUS ConvertHDIFrontEndTypeToCoreType(OSW_USB_FRONTEND_TYPE fe_type , PRODUCER_DEV_TYPE *prod_type);

#endif /*ENABLE_USB_FRONTEND_SUPPORT */
#if defined (CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info);
static PNP_DEVICE_TYPE_EX GetCoreUSBDeviceType(OSW_USB_DEV_TYPE usb_dev_type);
static PNP_DEVICE_TYPE_EX GetCoreRGMIIDeviceType(OSW_DEV_TYPE rgmii_dev_type);
static PNP_BUS_TYPE GetCorePnPBusType(OSW_BUS_TYPE bus_type);
STATUS  GetPnPDeviceSlotToUpdate(PNP_DEVICE_INFO_EX **pnp_dev_info, int device_no, BOOLEAN clearFlag);
static STATUS UpdateUSBDeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status);
static void UpdateESATADeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status);
static STATUS UpdateRGMIIDeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status);
static PNP_PARTITION_TYPE CoreRetrieveDevicePartitionType(PNP_PARTITION_SUB_TYPE partition_sub_type);
#endif /* (CDI) || (ENABLE_JUNGO_USB_SUPPORT) */

STATUS NotifyAPP(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status, HDI_PNP_DEVICE_EVENT event);
#ifdef ENABLE_TEVEL_SENSOR
static STATUS NotifyMWClient(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status, HDI_PNP_DEVICE_EVENT event);
#endif

#if defined (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
static void NotifyXTV(PNP_DEVICE_INFO_EX *pnp_device_info, HDI_PNP_DEVICE_EVENT event);
static void UpdateXTVPnpUSBDeviceInfo(USHORT free_slot, CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification);
static void UpdateXTVPnpESATADeviceInfo(USHORT free_slot, CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification);
extern XSTATUS X48_CONMGR_NotifyEvent(XCONMGR_MESSAGE *msg);

#endif /*ENABLE_USB_XTVLITE_SUPPORT || ENABLE_USB_FRONTEND_SUPPORT*/
#ifdef ENABLE_WIFI_SUPPORT
OSW_STATUS CORENotifyWifiEvent(OSW_PNP_USB_WIFI_DEV_EVENT wifi_event, UBYTE device_no);
#endif /*ENABLE_WIFI_SUPPORT*/

#if (defined (CDI) && defined (IP_STACK_USED))
OSW_STATUS CORENotifyNetworkDeviceStatus(OSW_NETWORK_DEVICE_STATUS *oswStatus);
#endif /* (CDI) & (IP_STACK_USED)*/

#ifdef CDI
HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn,
                   PRODUCER_DEV_TYPE *prod_dev_type,
                   PRODUCER_DEV_SUB_TYPE *prod_sub_type);

HDI_STATUS CORESetDemuxGroupCapabilities(USHORT num_demux_groups, DEMUX_GROUP_CAPABILITIES *demux_group_caps);
static STATUS GetProducerDevInfo(XCONNECTION xconn,
                   PRODUCER_DEV_TYPE *prod_dev_type,
                   PRODUCER_DEV_SUB_TYPE *prod_sub_type);
static STATUS ConvertCoreFrontEndSubTypeToApiSubType(FRONTEND_SUB_TYPE *frontend_sub_type,
                                                     PRODUCER_DEV_SUB_TYPE prod_sub_type);
static void UpdateNumberOfRFFrontends(ULONG fe_indx);
static void SetFrontEndCapabilities(ULONG fe_indx,  RF_FE_CAPS * ptunercaps);
static void ConvertToCoreTunerSubTypes(ULONG fe_types, ULONG *core_fe_types);
static void ConvertToCoreTunerCapability(TUNER_MODE tuner_mode, CORE_TUNER_CAPABILITY * core_tuner_caps);
static void RESCacheDemuxGroupDetails(USHORT   num_demux_groups, DEMUX_GROUP_CAPABILITIES  *demux_group_caps);
static void CalculateRequiredCacheSize(USHORT   num_demux_groups,
                                        DEMUX_GROUP_CAPABILITIES  *demux_group_caps,
                                        ULONG  *required_cache_size);
static BOOLEAN IsCacheMemoryAvailable(ULONG required_cache_size);
static void XCCreateDemuxLink (XC_DEMUX *pdemux , DemuxInfo * demux_info);
static void AddConsumersToDemuxLink (XC_DEMUX *pdemux , DemuxInfo * demux_info);
static void AddProducersToDemuxLink (XC_DEMUX *pdemux , DemuxInfo* demux_info);
#endif


static void XCFileConvertHDIErrorToXconnError(HDI_STATUS error,
                                                         XCONN_CONNECT_RESULT *xconn_error);

/* ULive01263677 */
static void CopyDeviceHDMI_V1( HDMI_INFO_V1 *pSrc, HDMI_INFO *pDest );
static void CopyDeviceTextDisplay_V1( TEXT_DISPLAY_INFO_V1 *pSrc, TEXT_INFO *pDest );
static void CopyDevicePower_V1( POWER_DEVICE_INFO_V1 *pSrc, POWER_DEVICE_INFO *pDest );


static STATUS XCInitDemux(XC_DEMUX *pdemux, UBYTE xconn_index);
static STATUS XCEndDemux(XC_DEMUX *pdemux, UBYTE xconn_index);

static void AddAllFileProducers( XC_DEMUX * pdemux);
static void AddAllFileConsumers( XC_DEMUX * pdemux);
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
static void AddAllPesFilterConsumers(XC_DEMUX *pdemux);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
static void AddAllNULLConsumers( XC_DEMUX * pdemux);
#ifdef FEATURE_SWESP
static void AddAllSharedDecoderConsumers( XC_DEMUX * pdemux);
#endif /* FEATURE_SWESP */
#ifdef ENABLE_MEDIA_GATEWAY
static void AddAllNetworkConsumers( XC_DEMUX * pdemux);
#endif
static STATUS GetRFDeviceIndex(ULONG front_end_type, ULONG device_no, ULONG *rf_indx);
#ifdef ENABLE_NWFILE_PLAYBACK
static void SetNetworkFileProducerURI(XC_NWFILE_PRODUCER *pnwfp, const XLOCATOR *src_cfg, XCONNID conn_id);
static STATUS SetAbrVodPlayPosition(CORE_CONNECTION *pcc);
static STATUS SetAbrLivePlayPosition(CORE_CONNECTION *pcc);
#endif /* ENABLE_NWFILE_PLAYBACK */

void ConvertDeviceStateToResAvailability(CORE_DEVICE_STATE core_device_state, RES_AVAILABILITY *res_avail);
extern  DEVICE_NO GetDemuxDeviceNum(XCONNECTION xconnection);

void XCResetDecoderMatrix(DEVICE_NO audio_dec_no, DEVICE_NO video_dec_no);
static void GetPnPDeviceState(USHORT device_no, PNP_DEVICE_STATE *dev_state);
static void SetPnPDeviceState(USHORT device_no, PNP_DEVICE_STATE dev_state);

static STATUS ConvertConsumerDeviceTypeToCoreDeviceType(CONSUMER_DEV_TYPE cons_type, CORE_DEVICE_TYPE *dev_type);
static void InitializeDemuxClassMethods(void);

#ifndef CDI
static void XCSetDemuxLink( XC_DEMUX * pdemux);
static void AddAllSupportedProducers( XC_DEMUX * pdemux);
static void AddAllSupportedConsumers( XC_DEMUX * pdemux );
#endif

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
static PNP_PARTITION_INFO* RetrieveFreePnPDeviceSlot(void);
static PNP_PARTITION_INFO* RetrievePnPDeviceInfo(UBYTE device_number);
static STATUS RemoveDeviceInfoFromPartitionList(UBYTE device_number);
static BOOLEAN IsXTVPartitionPresent(SHIMDeviceName device_name, ULONG num_of_partitions);
static STATUS CORESetPnpDeviceInfo(SHIMDeviceName device_name, PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX* pnp_dev_status);
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
static BOOLEAN COREIsDeviceXtvFS(UBYTE *devName, UBYTE* par_name);
#endif

#ifdef ENABLE_USBCAM_SUPPORT
static void SetUsbcamPresence(BOOLEAN status);
static BOOLEAN CheckUsbDevicePresenceforDVRMediaPlay(void);
#endif /*ENABLE_USBCAM_SUPPORT*/

/*******************************************************************************
 *        INITIALISATION FUNCTIONS
 *******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : XCInitIPAndMemoryFrontends
 *  Description   : Called once on system to initialize number of producers
 *
 *
 *  Parameters    : None.
 *  Changes       : Producer structure.
 *  Returns       : None.
 *
 ******************************************************************************/
/* GET - IP  CQ1134276 */

void XCInitIPAndMemoryFrontends(void)
{
    DEVICE_NO num_of_devices = 0;
    HDI_STATUS status = 0;
    UBYTE loop_idx = 0;

    status = HDIGetNumberOfDevices(HDI_DEVICE_IP_FRONT_END, &num_of_devices);
    if( OK == status )
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCInitIPAndMemoryFrontends",
                          "Number of IP Frontends: %u", num_of_devices));
        xc_core_num_ip_frontends = num_of_devices;
        for (loop_idx = 0; loop_idx < xc_core_num_ip_frontends; loop_idx++)
        {
            xc_ip_frontends[loop_idx].prod.prod_device.dev_no = loop_idx;
            xc_ip_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_NW_PRODUCER;
            xc_ip_frontends[loop_idx].prod.prod_device.dev_sub_type  = (ULONG) DEVICE_NW_PROD_IP;
        }
    }
    else
    {
        xc_core_num_ip_frontends = NO_DEVICE_PRESENT;
    }

    status = HDIGetNumberOfDevices(HDI_DEVICE_MEMORY_FRONT_END, &num_of_devices);
    if( OK == status )
    {

        xc_core_num_nwf_frontends = num_of_devices;
        for (loop_idx = 0; loop_idx < xc_core_num_nwf_frontends; loop_idx++)
        {
            xc_mem_frontends[loop_idx].prod.prod_device.dev_no = loop_idx;
            xc_mem_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_NW_PRODUCER;
            xc_mem_frontends[loop_idx].prod.prod_device.dev_sub_type  = (ULONG)DEVICE_NW_PROD_MEMORY;
        }
    }
    else
    {
        xc_core_num_nwf_frontends = NO_DEVICE_PRESENT;
    }

}


/*******************************************************************************
 *
 *  Function Name : XCInitResources
 *  Description   : Called once on system to initialize consumers and producers
 *        before any action is done using them.
 *
 *  Parameters    : None.
 *  Changes       : producer and consumer structures.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCInitResources(void)
{
    UBYTE  loop_idx;

    /* Initialise RF FrontEnds */
    XCInitializeRFClassMethods(&rf_class);

    for(loop_idx = 0; loop_idx < CORE_MAX_NUM_RF_FE; loop_idx++)
    {
        XCRFFrontendInitConstruct((XC_FRONTEND_PRODUCER*)&(xc_rf_frontends[loop_idx]));

        if(IsLNBPresent(xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type, loop_idx))
        {
            InitialiseHardwareControl(xc_rf_frontends[loop_idx].prod.prod_device.dev_no);
        }
    }

    /* Initialise NW front-ends */
    XCInitializeIPClassMethods(&ip_class);
#ifdef ENABLE_NWFILE_PLAYBACK
    XCInitializeNWFileClassMethods(&nwf_class);
#endif
    for (loop_idx = 0; loop_idx < CORE_MAX_NUM_NW_FE; loop_idx++)
    {
        XCIpFrontendInitConstruct((XC_IPFE_PRODUCER*)&(xc_ip_frontends[loop_idx]), loop_idx);
#ifdef ENABLE_NWFILE_PLAYBACK
        XCNwFileProducerInitConstruct((XC_PRODUCER*)&(xc_mem_frontends[loop_idx]),loop_idx);
#endif
    }

    /* Initialise decoder. ZZZZZZZZZZZZZ
    This function is going to assign the modules
    to the decoder. At the momment, we have only one video-module, one
    audio-module, etc. This must be changed in the future if we want to
    have more than one decoder. */
    XCInitializeDecoderClassMethods(&dec_cons_class);
    for (loop_idx = 0; loop_idx < xc_num_decoders; loop_idx++)
    {
        XCDecoderInitConstruct((XC_DECODER_CONSUMER*)&(xc_decoders[loop_idx]), loop_idx);
    }

    /* Initialise array to hold details of files being used for playing */
    XCInitializeFileProdClassMethods(&file_prod_class);
    for (loop_idx = 0; loop_idx < XC_MAX_NUM_PLAY_FILES; loop_idx++)
    {
        XCFileProducerInitConstruct((XC_FILE_PRODUCER*)&(xc_play_files[loop_idx]), loop_idx);
    }

    /* Initialise array to hold details of files being used for recording */
    XCInitializeFileConsClassMethods(&file_cons_class);
    for (loop_idx = 0; loop_idx < XC_MAX_NUM_RECORD_FILES; loop_idx++)
    {
        XCFileConsumerInitConstruct((XC_FILE_CONSUMER*)&(xc_record_files[loop_idx]), loop_idx);
    }

    XCNullConsumerInitMethods(&null_cons_class);
    /* Initialise array to hold details of null consumers */
    for (loop_idx = 0; loop_idx < XC_MAX_NUM_NULL_CONSUMERS; loop_idx++)
    {
        XCNullConsumerInitConstruct((XC_NULL_CONSUMER*)&(xc_null_consumers[loop_idx]), loop_idx);
    }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* PES_FILTER_CONSUMER re-uses NULL_CONS class with CORE_DEVICE_TYPE DEVICE_TYPE_PESFILTER_CONSUMER */
    for (loop_idx = 0; loop_idx < XC_MAX_PESFILTER_CONSUMERS; loop_idx++)
    {
        XCNullConsumerInitConstruct((XC_NULL_CONSUMER*)&(xc_pesfilter_consumers[loop_idx]), loop_idx);
        xc_pesfilter_consumers[loop_idx].cons.cons_device.dev_type = DEVICE_TYPE_PESFILTER_CONSUMER;

        /* CASM/Verifier not involved in SCD xcon since SCD services are not CA scrambled */
        xc_pesfilter_consumers[loop_idx].cons.ca_enable_service = NULL;
    }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_MEDIA_GATEWAY
    /* Initialise array to hold details of network consumers being used for streaming to vertical devices */
    XCNetworkConsumerInitMethods(&network_cons_class);
    for (loop_idx = 0; loop_idx < XC_MAX_NUM_NETWORK_CONSUMERS; loop_idx++)
    {
        XCNetworkConsumerInitConstruct((XC_NETWORK_CONSUMER*)&(xc_network_consumers[loop_idx]), loop_idx);
    }
#endif /* ENABLE_MEDIA_GATEWAY */

#ifdef ENABLE_SYNC_AND_GO
    XCDummyConsumerInitMethods(&dummy_cons_class);
    for (loop_idx=0; loop_idx < XC_MAX_NUM_DUMMY_CONSUMER; loop_idx++)
    {
        XCDummyConsumerInitConstruct((XC_CONSUMER*)&(xc_dummy_consumers[loop_idx]), loop_idx);
    }
#endif /* ENABLE_SYNC_AND_GO */

    InitializeDemuxClassMethods();

}
/****************************************************************************
 *
 *  Function Name : RESGetSatProdForDld
 *  Description   : To get the first sat producer from RF array
 *
 *  Arguments In  :
 *  Arguments Out : ULONG *rf_indx
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS RESGetSatProdForDld(ULONG *rf_indx)
{
    ULONG loop_idx;
    STATUS ret_status = NOT_OK;

    for(loop_idx = 0; loop_idx < CORE_MAX_NUM_RF_FE; loop_idx++)
    {
        if(xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_SAT)
        {
            *rf_indx = loop_idx;
            ret_status = OK;
            break;
        }
    }
    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : RESGetNthDevNoByDevSubType
 *  Description   : To get the Nth frontend device number from RF array
 *
 *  Arguments In  : front_end_type - Type of front end device
 *                        instance - front end device instance
 *                        DEVICE_NO - Device number from RF array
 *
 *  Arguments Out : DEVICE_NO - Device number from RF array
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS RESGetNthDevNoByDevSubType(ULONG front_end_type, ULONG instance, DEVICE_NO *dev_no)
{
    ULONG loop_idx = 0;
    STATUS ret_status = NOT_OK;
    ULONG local_instance = 0;

	if(front_end_type == (ULONG)PDT_SATFRONTEND)
	{
	    for(loop_idx = 0; loop_idx < CORE_MAX_NUM_RF_FE; loop_idx++)
	    {
	        if((xc_rf_frontends[loop_idx].prod.prod_device.dev_type == DEVICE_TYPE_TUNER) &&
	           (xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type == DEVICE_TUNER_SAT) &&
	           (local_instance++ == instance))
	        {
	            *dev_no = xc_rf_frontends[loop_idx].prod.prod_device.dev_no;
	            ret_status = OK;
	            break;
	        }
	    }
	}

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : GetRFDeviceIndex
 *  Description   : To get RF array index of given RF producer.
 *
 *  Arguments In  : front_end_type - Type of front end device
 *                  device_no - numerical no of the device
 *  Arguments Out : ULONG *rf_indx
 *
 *  Returns       : OK
 *                  PARAMETER_ERROR
 *
 ******************************************************************************/
static STATUS GetRFDeviceIndex(ULONG front_end_type, ULONG device_no, ULONG *rf_indx)
{
    ULONG loop_idx  = 0;
    STATUS ret_status = NOT_OK;

    for(loop_idx = 0; loop_idx < CORE_MAX_NUM_RF_FE; loop_idx++)
    {
        if((xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type & front_end_type) && (xc_rf_frontends[loop_idx].prod.prod_device.dev_no == device_no))
        {
            *rf_indx = loop_idx;
            ret_status = OK;
        }
    }
    return(ret_status);
}

/****************************************************************************
 *
 *  Function Name : GetRfRange
 *  Description   : To get RF frequencies set by driver
 *
 *  Arguments In  : front_end_type - Type of front end device
 *                  device_no - numerical no of the device
 *  Arguments Out : min_frequency -  Tuner acceptable Lower frequency
 *                  max_frequency - Tuner acceptable higher frequency
 *
 *  Returns       : OK
 *                  PARAMETER_ERROR
 *
 ******************************************************************************/
STATUS GetRfRange(ULONG front_end_type, ULONG device_no, ULONG *min_frequency, ULONG *max_frequency)
{
    STATUS status = OK;
    ULONG rf_indx = 0;

    if (front_end_type == (ULONG)PDT_SATFRONTEND)
    {
        status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device_no, &rf_indx);
        if(OK == status)
        {
            *min_frequency = xc_rf_frontends[rf_indx].fe_caps.satCaps.min_frequency;
            *max_frequency = xc_rf_frontends[rf_indx].fe_caps.satCaps.max_frequency;
        }
    }
    else
    {
        status = PARAMETER_ERROR;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : RESGetProducerDeviceState
 *  Description   : To get the Device state for the specified RF type.
 *
 *  Arguments In  : PRODUCER_DEV_TYPE device_type - Type of front end device
 *                  device_no - numerical no of the device
 *  Arguments Out : PROD_DEVICE_STATE *prod_dev_state
 *
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS RESGetProducerDeviceState(DEVICE_NO device_no, PRODUCER_DEV_TYPE device_type , PROD_DEVICE_STATE *prod_dev_state )
{
    ULONG rf_indx = 0;
    STATUS ret_status = NOT_OK;

    switch(device_type)
    {
        case PDT_SATFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device_no, &rf_indx);
        break;

        case PDT_CABLEFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_CABLE, device_no, &rf_indx);
        break;

        case PDT_DTTVFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_TERR, device_no, &rf_indx);
        break;

        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
        case PDT_FILE:
            *prod_dev_state = PROD_DEV_INT;
            ret_status = OK;
        break;

        default:
        break;
    }
    if((OK == ret_status) &&
        ((device_type == (ULONG)PDT_SATFRONTEND) || (device_type == (ULONG)PDT_CABLEFRONTEND) || (device_type == (ULONG)PDT_DTTVFRONTEND)))
    {
        *prod_dev_state = xc_rf_frontends[rf_indx].prod_dev_state;
    }

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : RESGetDeviceTypeAndSubType
 *  Description   : To get the core Device type and sub type for given PDT.
 *
 *  Arguments In  : PRODUCER_DEV_TYPE device_type - Type of front end device
 *
 *  Arguments Out : CORE_DEVICE_TYPE *core_dev_type
 *                  ULONG *sub_dev_type
 *
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS RESGetDeviceTypeAndSubType(PRODUCER_DEV_TYPE device_type , CORE_DEVICE_TYPE *core_dev_type, ULONG *sub_dev_type )
{

    STATUS ret_status = OK;

    switch(device_type)
    {
        case PDT_SATFRONTEND:
            *sub_dev_type = (ULONG)DEVICE_TUNER_SAT;
            *core_dev_type = DEVICE_TYPE_TUNER;
        break;

        case PDT_CABLEFRONTEND:
            *sub_dev_type = (ULONG)DEVICE_TUNER_CABLE;
            *core_dev_type = DEVICE_TYPE_TUNER;
        break;

        case PDT_DTTVFRONTEND:
            *sub_dev_type = (ULONG)DEVICE_TUNER_TERR;
            *core_dev_type = DEVICE_TYPE_TUNER;
        break;

        case PDT_FILE:
            *sub_dev_type = (ULONG)DEVICE_FILE_PLAYBACK;
            *core_dev_type = DEVICE_TYPE_FILE;
        break;

        case PDT_MEMORYFRONTEND:
            *sub_dev_type = (ULONG)DEVICE_NW_PROD_MEMORY;
            *core_dev_type = DEVICE_TYPE_NW_PRODUCER;
        break;

        case PDT_IPFRONTEND:
            *sub_dev_type = (ULONG)DEVICE_NW_PROD_IP;
            *core_dev_type = DEVICE_TYPE_NW_PRODUCER;
        break;
        default:
        ret_status = NOT_OK;
        break;
    }

    return ret_status;
}

#ifdef CDI
/*******************************************************************************
 *
 *  Function Name   : AddConsumersToDemuxLink
 *  Description     : Add all the decoders to the demux link based on the demux
 *                    capabilty
 *  Parameters      : XC_DEMUX *pdemux[IN]
 *                    DemuxInfo * demux_info[IN]
 *
 *  Changes         : NONE
 *  Returns         : NONE
 ******************************************************************************/
static void AddConsumersToDemuxLink (XC_DEMUX *pdemux , DemuxInfo * demux_info)
{
    DEMUX_CAPABILITY_EX    *capabilties_ex  = (DEMUX_CAPABILITY_EX *)(demux_info->capabilties_ex);
    USHORT                  dev_indx        = 0;
    USHORT                  caps_dev_indx   = 0;
    USHORT                  cons_cnt        = 0;

    for(dev_indx = 0; dev_indx < CORE_MAX_NUM_DECODERS; dev_indx++)
    {
        for(caps_dev_indx = 0; caps_dev_indx < MAX_CONSUMERS; caps_dev_indx++)
        {
            if(capabilties_ex->decoders[caps_dev_indx] == INVALID_DEVICE)
            {
                break;
            }
            if((xc_decoders[dev_indx].cons.cons_device.dev_no == capabilties_ex->decoders[caps_dev_indx]))
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_decoders[dev_indx].cons.cons_device);
                cons_cnt++;
                break;
            }
        }
    }

#ifdef FEATURE_SWESP
    AddAllSharedDecoderConsumers(pdemux);
#endif /* FEATURE_SWESP */
    AddAllFileConsumers(pdemux);

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    AddAllPesFilterConsumers(pdemux);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    AddAllNULLConsumers(pdemux);
#ifdef ENABLE_MEDIA_GATEWAY
    AddAllNetworkConsumers(pdemux);
#endif /* ENABLE_MEDIA_GATEWAY */

}

/*******************************************************************************
 *
 *  Function Name   : AddProducersToDemuxLink
 *  Description     : Add all the producers to the demux link based on the demux
 *                    capabilty
 *
 *  Parameters      : XC_DEMUX *pdemux[IN]
 *                    DemuxInfo * demux_info[IN]
 *
 *  Changes         : NONE
 *  Returns         : NONE
 ******************************************************************************/
static void AddProducersToDemuxLink (XC_DEMUX *pdemux , DemuxInfo* demux_info)
{
    DEMUX_CAPABILITY_EX    *capabilties_ex  = (DEMUX_CAPABILITY_EX *)(demux_info->capabilties_ex);
    USHORT                  prod_cnt        = 0;
    USHORT                  dev_indx        = 0;
    USHORT                  caps_dev_indx   = 0;

    for(dev_indx = 0; dev_indx < CORE_MAX_NUM_RF_FE; dev_indx++)
    {
        for(caps_dev_indx = 0; caps_dev_indx < MAX_PRODUCERS; caps_dev_indx++)
        {
            if(capabilties_ex->rf_frontends[caps_dev_indx] == INVALID_DEVICE)
            {
                break;
            }
            if((xc_rf_frontends[dev_indx].prod.prod_device.dev_no == capabilties_ex->rf_frontends[caps_dev_indx]))
            {
                pdemux->demux_link.prod_devices[prod_cnt] = &xc_rf_frontends[dev_indx].prod.prod_device;
                prod_cnt++;
                break;
            }
        }
    }

    for(dev_indx = 0; dev_indx < CORE_MAX_NUM_NW_FE; dev_indx++)
    {
        for(caps_dev_indx = 0; caps_dev_indx < MAX_PRODUCERS; caps_dev_indx++)
        {
            if(capabilties_ex->memory_frontends[caps_dev_indx] == INVALID_DEVICE)
            {
                break;
            }
            if((xc_mem_frontends[dev_indx].prod.prod_device.dev_no == capabilties_ex->memory_frontends[caps_dev_indx]))
            {
                pdemux->demux_link.prod_devices[prod_cnt] = &xc_mem_frontends[dev_indx].prod.prod_device;
                prod_cnt++;
                break;
            }
        }
    }

    for(dev_indx = 0; dev_indx < CORE_MAX_NUM_NW_FE; dev_indx++)
    {
        for(caps_dev_indx = 0; caps_dev_indx < MAX_PRODUCERS; caps_dev_indx++)
        {
            if(capabilties_ex->ip_frontends[caps_dev_indx] == INVALID_DEVICE)
            {
                break;
            }
            if((xc_ip_frontends[dev_indx].prod.prod_device.dev_no == capabilties_ex->ip_frontends[caps_dev_indx]))
            {
                pdemux->demux_link.prod_devices[prod_cnt] = &xc_ip_frontends[dev_indx].prod.prod_device;
                prod_cnt++;
                break;
            }
        }
    }

    AddAllFileProducers(pdemux);
}

/*******************************************************************************
 *
 *  Function Name   : XCCreateDemuxLink
 *  Description     : Creates the demux link from demux group capabilties.
 *                    Demux Link provides the link with its producers & consumers.
 *  Parameters      : XC_DEMUX *pdemux[IN]
 *                    DemuxInfo * demux_info[IN]
 *
 *  Changes         : NONE
 *  Returns         : NONE
 ******************************************************************************/
static void XCCreateDemuxLink (XC_DEMUX *pdemux , DemuxInfo * demux_info)
{
    static ULONG no_of_demuxes = 0;

    ++no_of_demuxes;

    /* Initialises Demux Link */
    memset(pdemux->demux_link.prod_devices, 0, sizeof(pdemux->demux_link.prod_devices));
    memset(pdemux->demux_link.cons_devices, 0, sizeof(pdemux->demux_link.cons_devices));

    AddProducersToDemuxLink(pdemux, demux_info);

    AddConsumersToDemuxLink(pdemux,demux_info);

    if(no_of_demuxes == xc_num_demuxes)
    {
        if(f_null_consumer == FALSE)
        {
            UpdateDemuxLinksForNullConsumers();
        }
        no_of_demuxes = 0;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCInitializeDemuxGroup
 *  Description   :  Initialises XC_DEMUX  structure
 *  Parameters  :
 *
 *  Changes      : NONE
 *  Returns       : NONE
 ******************************************************************************/
void XCInitializeDemuxGroup(void)
{
    UBYTE                       *demux_cache_ptr    = f_demux_group_cache_ptr;
    DEMUX_GROUP_CAPABILITIES    *demux_group_caps   = NULL;
    DemuxInfo                   *demux_info         = NULL;
    DEMUX_CAPABILITY_EX         *capabilties_ex     = NULL;
    ULONG                       xc_demux_idx        = 0;
    USHORT                      demux_grp_no        = 0;
    USHORT                      demux_no            = 0;
    USHORT                      loop_idx            = 0;
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
    USHORT                      dev_loop_idx        = 0;
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */

    if(f_demux_group_cache_ptr != NULL)
    {
        XCGetLock();

        for (; demux_grp_no < xc_num_demux_groups; demux_grp_no++)
        {
            demux_group_caps = (DEMUX_GROUP_CAPABILITIES *)demux_cache_ptr;
            for(demux_no = 0; demux_no < demux_group_caps->num_demuxes; demux_no++)
            {
                demux_info   =  demux_group_caps->demux_info + demux_no;
                capabilties_ex = (DEMUX_CAPABILITY_EX *)(demux_info->capabilties_ex);
                xc_demuxes[xc_demux_idx].demux_device.dev_type = DEVICE_TYPE_DEMUX;
                xc_demuxes[xc_demux_idx].demux_device.dev_no = demux_info->demux_no;
                xc_demuxes[xc_demux_idx].demux_device.dev_state = DEVICE_UNALLOCATED;
                xc_demuxes[xc_demux_idx].demux_device.dev_capability = capabilties_ex->capability;
                xc_demuxes[xc_demux_idx].num_data_filters       = capabilties_ex->num_data_filters;
                xc_demuxes[xc_demux_idx].num_section_filters    = capabilties_ex->num_section_filters;
#ifdef FEATURE_SWESP
                /* if any demux having shared_decoder_support, core considering that demux as a virtual demux and substituion xcon only uses that demux.
                  * virtual demux will be informed from SHIM in last demux group idx and last demux index.
                  */
                xc_demuxes[xc_demux_idx].shared_decoder_support    = capabilties_ex->shared_decoder_support;
#elif defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
                /* if demux is reserved, then device capablity will not set. This ensure that, no producer and consumer
                 * will not attached to this reserved demux. Hence this demux won't be allocated for any xconnection
                 */
                xc_demuxes[xc_demux_idx].reserved_for_live_via_swtsp    = capabilties_ex->reserved_for_live_via_swtsp;
#ifndef ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE
                if (xc_demuxes[xc_demux_idx].reserved_for_live_via_swtsp == TRUE)
                {
                    xc_demuxes[xc_demux_idx].demux_device.dev_capability = 0;
                    xc_demuxes[xc_demux_idx].num_data_filters = 0;
                    for (dev_loop_idx = 0; dev_loop_idx < MAX_FE_SUPPORTED; dev_loop_idx ++)
                    {
                        capabilties_ex->rf_frontends[dev_loop_idx]     = INVALID_DEVICE;
                        capabilties_ex->memory_frontends[dev_loop_idx] = INVALID_DEVICE;
                        capabilties_ex->ip_frontends[dev_loop_idx]     = INVALID_DEVICE;
                    }

                    for (dev_loop_idx = 0; dev_loop_idx < MAX_DECODERS_SUPPORTED; dev_loop_idx ++)
                    {
                        capabilties_ex->decoders[dev_loop_idx] = INVALID_DEVICE;
                    }
                }
#endif /* ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE */
#endif
                xc_demuxes[xc_demux_idx].pcr_pid                = INVALID_PCR_PID;
                xc_demuxes[xc_demux_idx].pcr_recovery_enabled   = FALSE;
                (void)HDIGetDemuxInputBufferSizeXt(demux_info->demux_no, &(xc_demuxes[xc_demux_idx + demux_no].input_buffer_size));
                /* If TRUE, driver supports clearing of the Component & PCR Pid
                 * This will avoid the no AV issues, if any of the previous service
                 * component/pcr pids matches with the new pids
                 */
                if (capabilties_ex->capability & DMC_CLEAR_PID)
                {
                    xc_demuxes[xc_demux_idx].clear_pid_supported = TRUE;
                }
                  /* Initialise core_connexction pointers */
                for (loop_idx = 0; loop_idx < MAX_XCONN_SHARING_DEMUX; loop_idx++)
                {
                    xc_demuxes[xc_demux_idx].pcc[loop_idx] = NULL;
                }
                XCCreateDemuxLink(&xc_demuxes[xc_demux_idx], demux_info);
                xc_demux_idx++;
            }
            demux_cache_ptr += sizeof(DEMUX_GROUP_CAPABILITIES);
            demux_cache_ptr += ((demux_group_caps->num_demuxes) * sizeof(DemuxInfo));
            demux_cache_ptr += ((demux_group_caps->num_demuxes) * sizeof(DEMUX_CAPABILITY_EX));
        }

        XCFreeLock();
    }
}
#else
/*******************************************************************************
 *
 *  Function Name : AddAllSupportedProducers
 *  Description   : Update the Producers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_PRODUCERS.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllSupportedProducers( XC_DEMUX * pdemux)
{
    USHORT prod_cnt = 0;
    USHORT dev_indx = 0;

    for(dev_indx = 0; dev_indx < xc_num_sat_frontends; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_SAT_FRONTEND_0 << dev_indx ) )
        {
            pdemux->demux_link.prod_devices[prod_cnt] = &(xc_rf_frontends[dev_indx].prod.prod_device);
            prod_cnt++;
        }

    }
    for(dev_indx = 0; dev_indx < xc_num_cable_frontends; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_CABLE_FRONTEND_0 << dev_indx ) )
        {
            pdemux->demux_link.prod_devices[prod_cnt] = &(xc_rf_frontends[xc_num_sat_frontends + dev_indx].prod.prod_device);
            prod_cnt++;
        }

    }
    for(dev_indx = 0; dev_indx < xc_num_dtt_frontends; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_DTTV_FRONTEND_0 << dev_indx ) )
        {
            pdemux->demux_link.prod_devices[prod_cnt] = &(xc_rf_frontends[xc_num_sat_frontends + xc_num_cable_frontends + dev_indx].prod.prod_device);
            prod_cnt++;
        }

    }
    for(dev_indx = 0; dev_indx < xc_core_num_nwf_frontends; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_MEMORY_FRONTEND_0 << dev_indx ) )
        {
            pdemux->demux_link.prod_devices[prod_cnt] = &(xc_mem_frontends[dev_indx].prod.prod_device);
            prod_cnt++;
        }

    }
    for(dev_indx = 0; dev_indx < xc_core_num_ip_frontends; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_IP_FRONTEND_0 << dev_indx ) )
        {
            pdemux->demux_link.prod_devices[prod_cnt] = &(xc_ip_frontends[dev_indx].prod.prod_device);
            prod_cnt++;
        }

    }

    AddAllFileProducers(pdemux);

}
/*******************************************************************************
 *
 *  Function Name : AddAllSupportedConsumers
 *  Description   : Update the consumers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_CONSUMER.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllSupportedConsumers( XC_DEMUX * pdemux )
{
    USHORT dev_indx = 0;
    USHORT cons_cnt = 0;

    for(; dev_indx < CORE_MAX_NUM_DECODERS; dev_indx++)
    {
        if(pdemux->demux_device.dev_capability & ( DMC_DECODER_0 << dev_indx) )
        {
            if(cons_cnt < MAX_CONSUMERS)
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_decoders[dev_indx].cons.cons_device);
                cons_cnt++;
            }
        }
    }

    AddAllFileConsumers(pdemux);

    AddAllNULLConsumers(pdemux);

}
/*******************************************************************************
 *
 *  Function Name : XCSetDemuxLink
 *  Description   : Update the demux link in XC_DEMUX for each demux based
 *                  on its capability.
 *
 *  Parameters    : DEVICE_NO demux_no, ULONG capability
 *  Changes       : connectivity arrays
 *  Returns       : none
 *
 ******************************************************************************/
 static void XCSetDemuxLink( XC_DEMUX * pdemux)
{
    static ULONG no_of_demuxes = 0;

    ++no_of_demuxes;

    /* Initialises Demux Link */
    memset(pdemux->demux_link.prod_devices, 0, sizeof(pdemux->demux_link.prod_devices));
    memset(pdemux->demux_link.cons_devices, 0, sizeof(pdemux->demux_link.cons_devices));

    /* Updated the demux link only for the available demuxes */
    if(no_of_demuxes <= xc_num_demuxes)
    {
        AddAllSupportedProducers(pdemux);

        AddAllSupportedConsumers(pdemux);

         if(no_of_demuxes == xc_num_demuxes)
         {
            if(f_null_consumer == FALSE)
            {
                UpdateDemuxLinksForNullConsumers();
            }
         }
     }
}
#endif

/*******************************************************************************
 *
 *  Function Name   : IsLNBPresent
 *  Description     : Checks lnb modes are supported
 *  Parameters      : ULONG dev_sub_type[IN]
 *                  : ULONG rf_indx [IN]
 *  Changes         : NONE
 *  Returns         : TRUE/FALSE
 ******************************************************************************/
BOOLEAN IsLNBPresent(ULONG dev_sub_type, ULONG rf_indx)
{
    BOOLEAN lnbcontrol = FALSE;

    if(rf_indx < CORE_MAX_NUM_RF_FE)
    {
        if(xc_rf_frontends[rf_indx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_SAT)
        {
            if(xc_rf_frontends[rf_indx].prod.prod_device.dev_capability & (ULONG)CORE_SAT_DVB_S)
            {
                if( xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbVoltage ||
                xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbCurrent ||
                xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbPulse )
                {
                    lnbcontrol = TRUE;
                }
            }
            else if(xc_rf_frontends[rf_indx].prod.prod_device.dev_capability & (ULONG)CORE_SAT_DVB_S2)
            {
                if( xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbVoltage ||
                xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbCurrent ||
                xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbPulse )
                {
                    lnbcontrol = TRUE;
                }
            }
        }
    }
    return (lnbcontrol);
}


/*******************************************************************************
 *
 *  Function Name : CORESetIPFrontEndsXt
 *  Description   : Drivers inform the Core of the types and number of
 *                  IPFE producers supported by the STB.
 *
 *  Parameters    :
 *       DEVICE_NO: number of IP front-ends.
 *  Changes       : front-end structures.
 *  Returns       :
 *              OK: the information has been stored properly.
 *          NOT_OK: number of front-ends too high.
 *
 ******************************************************************************/

HDI_STATUS CORESetIPFrontEndsXt(UBYTE num_devices)
{
    ULONG loop_idx = 0;
    /* Ip frontend */
    xc_core_num_ip_frontends = num_devices;
    xc_core_num_nwf_frontends = num_devices;

    for (loop_idx = 0; loop_idx < xc_core_num_ip_frontends; loop_idx++)
    {
        xc_ip_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_NW_PRODUCER;
        xc_ip_frontends[loop_idx].prod.prod_device.dev_sub_type  = (ULONG)DEVICE_NW_PROD_IP;
    }
    for (loop_idx = 0; loop_idx < xc_core_num_nwf_frontends; loop_idx++)
    {
        xc_mem_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_NW_PRODUCER;
        xc_mem_frontends[loop_idx].prod.prod_device.dev_sub_type  = (ULONG)DEVICE_NW_PROD_MEMORY;
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : CORESetMemoryFrontEndsXt
 *  Description   : Drivers inform the Core of the types and number of
 *        Memory producers supported by the STB.
 *
 *  Parameters    :
 *       DEVICE_NO: number of IP front-ends.
 *  Changes       : front-end structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        NOT_OK: number of front-ends too high.
 *
 ******************************************************************************/

HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices)
{
    return(CORESetIPFrontEndsXt(num_devices));
}

#ifdef CDI
 /*******************************************************************************
 *
 *  Function Name : CORESetRfFrontendCapabilities
 *  Description   : Drivers inform the Core with the number of
 *        frontend supported by the STB and its capabilities.
 *
 *  Parameters    :
 *        DEVICE_NO num_devices
 *        FRONTEND_CAPABILITIES *capabilties_ex
 *
 *  Changes       : front-end structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        NOT_OK: number of front-ends too high.
 *        PARAMETER_ERROR
 *
 ******************************************************************************/

HDI_STATUS CORESetRfFrontendCapabilities (DEVICE_NO num_devices, FRONTEND_CAPABILITIES *capabilties_ex)
{
    HDI_STATUS  ret_status  = OK;
    ULONG       fe_indx     = 0;
    ULONG       caps_indx   = 0;
    ULONG       fe_types    = 0;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "CORESetRfFrontendCapabilities",
                     "Number of RF Frontends: %u", num_devices));

    if ((num_devices == 0) || (capabilties_ex == NULL) )
    {
        ret_status = PARAMETER_ERROR;
    }
    if(num_devices > CORE_MAX_NUM_RF_FE)
    {
        ret_status = NOT_OK;
    }

    if(OK == ret_status)
    {
        /* Loop through the given number of rf frontends and store the details */
        for(; fe_indx  < num_devices; fe_indx++, capabilties_ex++)
        {
            xc_rf_frontends[fe_indx].prod.prod_device.dev_type = DEVICE_TYPE_TUNER;
            ConvertToCoreTunerSubTypes(capabilties_ex->fe_types, &fe_types);
            xc_rf_frontends[fe_indx].prod.prod_device.dev_sub_type = fe_types;
            xc_rf_frontends[fe_indx].prod.prod_device.dev_no =  capabilties_ex->device_no;
            xc_rf_frontends[fe_indx].tune_request_qualifier = 0;
            xc_rf_frontends[fe_indx].digital_tune_type = DIGITAL_TUNE_ALL;
            xc_rf_frontends[fe_indx].prod_dev_state = PROD_DEV_INT;

            /* Loop through the number of capabilities or each tuner
             * Note: If the tuner is capable of both DVB-S & DVB-S2 we will get
             * numOfCaps as 2 */
            for(caps_indx = 0; caps_indx < capabilties_ex->numOfCaps; caps_indx++)
            {
                /* Store all the capabilities for each tuner */
                SetFrontEndCapabilities(fe_indx, capabilties_ex->pTunerCaps);
                capabilties_ex->pTunerCaps++;
            }
            /* Update the number of each RF front end type */
            UpdateNumberOfRFFrontends(fe_indx);
        }

        /* Initialise the remaining rf array with invalid device numbers */
        for(; fe_indx  < CORE_MAX_NUM_RF_FE; fe_indx++)
        {
            xc_rf_frontends[fe_indx].prod.prod_device.dev_no = INVALID_DEVICE;
        }

        xc_core_num_sat_frontends = xc_core_num_connected_sat_frontends = xc_num_sat_frontends;
        xc_core_num_cable_frontends = xc_core_num_connected_cable_frontends = xc_num_cable_frontends;
        xc_core_num_dtt_frontends = xc_core_num_connected_dtt_frontends = xc_num_dtt_frontends;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name    : UpdateNumberOfRFFrontends
 *  Description      : Update all the globals which provides the total number of
 *                     sat,cable & terrestrial front ends
 *
 *  Parameters       : ULONG fe_indx to get the device type from rf array.
 *  Returns          : none
 *
 ******************************************************************************/
static void UpdateNumberOfRFFrontends(ULONG fe_indx)
{
    if(xc_rf_frontends[fe_indx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_SAT )
        xc_num_sat_frontends++;

    if(xc_rf_frontends[fe_indx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_CABLE )
            xc_num_cable_frontends++;

    if(xc_rf_frontends[fe_indx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_TERR )
            xc_num_dtt_frontends++;

}

/*******************************************************************************
 *
 *  Function Name    : SetFrontEndCapabilities
 *  Description      : Update all the globals which provides the total number of
 *                     sat,cable & terrestrial front ends
 *
 *  Parameters       : ULONG fe_indx - rf array index where to store the caps.
 *                      RF_FE_CAPS * ptunercaps - caps reported from SHIM
 *  Returns          : none
 *
 ******************************************************************************/
static void SetFrontEndCapabilities(ULONG fe_indx,  RF_FE_CAPS * ptunercaps)
{
    CORE_TUNER_CAPABILITY tuner_caps = 0;

    switch(ptunercaps->fe_type)
    {
        case FRONTEND_SATELLITE:
            ConvertToCoreTunerCapability(ptunercaps->u.satCaps.mode, &tuner_caps);
            xc_rf_frontends[fe_indx].prod.prod_device.dev_capability |= (ULONG)tuner_caps;

            xc_rf_frontends[fe_indx].fe_caps.satCaps.min_frequency = ptunercaps->min_frequency;
            xc_rf_frontends[fe_indx].fe_caps.satCaps.max_frequency= ptunercaps->max_frequency;

            /* Store DVB-S & DVB-S2 caps seperately as SHIM is reporting as twod diff set of caps */
            if(tuner_caps & CORE_SAT_DVB_S)
            {
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s.mod = ptunercaps->u.satCaps.mod;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s.rolloff = ptunercaps->u.satCaps.rolloff;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbVoltage = ptunercaps->u.satCaps.bLnbVoltage;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbCurrent = ptunercaps->u.satCaps.bLnbCurrent;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbPulse = ptunercaps->u.satCaps.bLnbPulse;
            }
            else if(tuner_caps & CORE_SAT_DVB_S2)
            {
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s2.mod = ptunercaps->u.satCaps.mod;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s2.rolloff = ptunercaps->u.satCaps.rolloff;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbVoltage = ptunercaps->u.satCaps.bLnbVoltage;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbCurrent = ptunercaps->u.satCaps.bLnbCurrent;
                xc_rf_frontends[fe_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbPulse = ptunercaps->u.satCaps.bLnbPulse;
            }
        break;
        case FRONTEND_CABLE:
            ConvertToCoreTunerCapability(ptunercaps->u.cableCaps.mode, &tuner_caps);
            xc_rf_frontends[fe_indx].prod.prod_device.dev_capability |= (ULONG)tuner_caps;

            xc_rf_frontends[fe_indx].fe_caps.cableCaps.min_frequency = ptunercaps->min_frequency;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.max_frequency= ptunercaps->max_frequency;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.extension_info = ptunercaps->u.cableCaps.extension_info;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.tuning_step = ptunercaps->u.cableCaps.tuning_step;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.auto_scanning = ptunercaps->u.cableCaps.auto_scanning;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.analogue_fe = ptunercaps->u.cableCaps.analogue_fe;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.auto_symbol = ptunercaps->u.cableCaps.auto_symbol;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.supported_qam_bitmap = ptunercaps->u.cableCaps.supported_qam_bitmap;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.channel_width = ptunercaps->u.cableCaps.channel_width;
            xc_rf_frontends[fe_indx].fe_caps.cableCaps.capture_range = ptunercaps->u.cableCaps.capture_range;
        break;
        case FRONTEND_TERRISTRIAL:
            ConvertToCoreTunerCapability(ptunercaps->u.terrCaps.mode, &tuner_caps);
            xc_rf_frontends[fe_indx].prod.prod_device.dev_capability |= (ULONG)tuner_caps;

            xc_rf_frontends[fe_indx].fe_caps.terrCaps.min_frequency = ptunercaps->min_frequency;
            xc_rf_frontends[fe_indx].fe_caps.terrCaps.max_frequency= ptunercaps->max_frequency;
            xc_rf_frontends[fe_indx].fe_caps.terrCaps.modulation.qam = ptunercaps->u.terrCaps.mod.qam;
            xc_rf_frontends[fe_indx].fe_caps.terrCaps.modulation.psk = ptunercaps->u.terrCaps.mod.psk;
            xc_rf_frontends[fe_indx].fe_caps.terrCaps.modulation.analogue= ptunercaps->u.terrCaps.mod.analogue;
            xc_rf_frontends[fe_indx].fe_caps.terrCaps.modulation.vsb = ptunercaps->u.terrCaps.mod.vsb;

        break;
        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name    : ConvertToCoreTunerSubTypes
 *  Description      : Converts SHIM frontend types to core sub device types
 *
 *
 *  Parameters       :TUNER_MODE tuner_mode[IN]
 *                    CORE_TUNER_CAPABILITY * core_tuner_caps[OUT]
 *  Returns          : none
 *
 ******************************************************************************/
static void ConvertToCoreTunerSubTypes(ULONG fe_types, ULONG *core_fe_types)
{
    *core_fe_types = 0;

    if(fe_types & FRONTEND_SATELLITE )
    {
        *core_fe_types |= DEVICE_TUNER_SAT;
    }
    if(fe_types & FRONTEND_CABLE)
    {
        *core_fe_types |= DEVICE_TUNER_CABLE;
    }
    if(fe_types & FRONTEND_TERRISTRIAL)
    {
        *core_fe_types |= DEVICE_TUNER_TERR;
    }
}

/*******************************************************************************
 *
 *  Function Name    : ConvertToCoreTunerCapability
 *  Description      : Converts SHIM tuner mode to core tuner caps
 *
 *
 *  Parameters       :TUNER_MODE tuner_mode[IN]
 *                    CORE_TUNER_CAPABILITY * core_tuner_caps[OUT]
 *  Returns          : none
 *
 ******************************************************************************/
static void ConvertToCoreTunerCapability(TUNER_MODE tuner_mode, CORE_TUNER_CAPABILITY * core_tuner_caps)
{

    switch(tuner_mode)
    {
        case SATELLITE_DVB_S:
            * core_tuner_caps = CORE_SAT_DVB_S;
        break;
        case SATELLITE_DVB_S2:
            * core_tuner_caps = CORE_SAT_DVB_S2;
        break;
        case SATELLITE_ABS_S:
            * core_tuner_caps = CORE_SAT_ABS_S;
        break;
        case CABLE_ANNEX_A:
            * core_tuner_caps = CORE_CABLE_ANNEX_A;
        break;
        case CABLE_ANNEX_B:
            * core_tuner_caps = CORE_CABLE_ANNEX_B;
        break;
        case CABLE_ANNEX_C:
            * core_tuner_caps = CORE_CABLE_ANNEX_C;
        break;
        case CABLE_ANNEX_D:
            * core_tuner_caps = CORE_CABLE_ANNEX_D;
        break;
        case CABLE_ANALOGUE:
            * core_tuner_caps = CORE_CABLE_ANALOGUE;
        break;
        case TERR_DVB_T:
            * core_tuner_caps = CORE_TERR_DVB_T;
        break;
        case TERR_DVB_T2:
            * core_tuner_caps = CORE_TERR_DVB_T2;
        break;
        case TERR_ATSC:
            * core_tuner_caps = CORE_TERR_ATSC;
        break;
        case TERR_ISDB_T:
            * core_tuner_caps = CORE_TERR_ISDB_T;
        break;
        case TERR_ANALOGUE:
            * core_tuner_caps = CORE_TERR_ANALOGUE;
        break;
        default:
        break;
    }
}

#else
/* Following functions are deprecated in CDI boxes */
/*******************************************************************************
 *        HDI REPORTING FUNCTIONS
 *******************************************************************************/
/*******************************************************************************
 *
 *  Function Name : CORESetRfFrontEndsXt
 *  Description   : Drivers inform the Core of the types and numbers of
 *        frontend supported by the STB.
 *
 *  Parameters    :
 *        DEVICE_NO: number of satellite front-ends.
 *        DEVICE_NO: number of cable front-ends.
 *        DEVICE_NO: number of terrestrial front-ends.
 *        DEVICE_NO: reserved for future uses.
 *        DECICE_NO: reserved for future uses.
 *  Changes       : front-end structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        NOT_OK: number of front-ends too high.
 *
 ******************************************************************************/
HDI_STATUS CORESetRfFrontEndsXt (DEVICE_NO satellite_front_end,
    DEVICE_NO cable_front_end, DEVICE_NO terrestrial_front_end,
                                 DEVICE_NO reserved_1, DEVICE_NO reserved_2)
{
    ULONG loop_idx      = 0;
    ULONG cable_end_idx = (satellite_front_end + cable_front_end);
    ULONG terr_end_idx  = (terrestrial_front_end + cable_end_idx);

    reserved_1 = reserved_1;
    reserved_2 = reserved_2;    /*To avoid Lint warning 715*/

    if ((satellite_front_end == 0) &&
       (cable_front_end == 0) &&
       (terrestrial_front_end == 0))
    {
        return PARAMETER_ERROR;
    }

    /* run-time check that we aren't breaking the bank */
    if (satellite_front_end > CORE_MAX_NUM_RF_FE)
    {
        return NOT_OK;
    }
    if (cable_front_end > CORE_MAX_NUM_RF_FE)
    {
        return NOT_OK;
    }
    if (terrestrial_front_end > CORE_MAX_NUM_RF_FE)
    {
        return NOT_OK;
    }

    /* preset the relevant number of structures */
    for (; loop_idx < satellite_front_end; loop_idx++)
    {
        xc_rf_frontends[loop_idx].prod.prod_device.dev_type     = DEVICE_TYPE_TUNER;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type = (ULONG)DEVICE_TUNER_SAT;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_no = loop_idx;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_capability = XC_FRONTEND_DVB_S;
        xc_rf_frontends[loop_idx].fe_caps.satCaps.min_frequency = 0;
        xc_rf_frontends[loop_idx].fe_caps.satCaps.max_frequency = 0;
        xc_rf_frontends[loop_idx].tune_request_qualifier = 0;
        xc_rf_frontends[loop_idx].digital_tune_type = DIGITAL_TUNE_ALL;
        xc_rf_frontends[loop_idx].prod_dev_state = PROD_DEV_INT;
    }
    for (; loop_idx < cable_end_idx; loop_idx++ )
    {
        xc_rf_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_TUNER;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type = (ULONG)DEVICE_TUNER_CABLE;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_no =  loop_idx - satellite_front_end ; /* or i - satellite_front_end */
        xc_rf_frontends[loop_idx].prod.prod_device.dev_capability = 0;
        xc_rf_frontends[loop_idx].fe_caps.cableCaps.min_frequency = 0;
        xc_rf_frontends[loop_idx].fe_caps.cableCaps.max_frequency = 0;
        xc_rf_frontends[loop_idx].tune_request_qualifier = 0;
        xc_rf_frontends[loop_idx].digital_tune_type = DIGITAL_TUNE_ALL;
        xc_rf_frontends[loop_idx].prod_dev_state = PROD_DEV_INT;
    }
    for (; loop_idx < terr_end_idx; loop_idx++)
    {
        xc_rf_frontends[loop_idx].prod.prod_device.dev_type = DEVICE_TYPE_TUNER;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_sub_type = (ULONG)DEVICE_TUNER_TERR;
        xc_rf_frontends[loop_idx].prod.prod_device.dev_no =  loop_idx - (satellite_front_end  + cable_front_end) ; /* or i - (satellite_front_end  + cable_front_end) */
        xc_rf_frontends[loop_idx].prod.prod_device.dev_capability = 0;
        xc_rf_frontends[loop_idx].fe_caps.terrCaps.min_frequency = 0;
        xc_rf_frontends[loop_idx].fe_caps.terrCaps.max_frequency = 0;
        xc_rf_frontends[loop_idx].tune_request_qualifier = 0;
        xc_rf_frontends[loop_idx].digital_tune_type = DIGITAL_TUNE_ALL;
        xc_rf_frontends[loop_idx].prod_dev_state = PROD_DEV_INT;
    }

    /* Initialise the remaining rf array with invalid device numbers */
    for(; loop_idx  < CORE_MAX_NUM_RF_FE; loop_idx++)
    {
        xc_rf_frontends[loop_idx].prod.prod_device.dev_no = INVALID_DEVICE;
    }

    xc_num_sat_frontends = satellite_front_end;
    xc_num_cable_frontends = cable_front_end;
    xc_num_dtt_frontends = terrestrial_front_end;

    xc_core_num_sat_frontends = xc_core_num_connected_sat_frontends = satellite_front_end;
    xc_core_num_cable_frontends = xc_core_num_connected_cable_frontends = cable_front_end;
    xc_core_num_dtt_frontends = xc_core_num_connected_dtt_frontends = terrestrial_front_end;

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CORESetLnbSupportedModesXt
 *  Description   : Drivers inform the Core of the LNB polarisation control
 *        methods supported by a frontend module.
 *
 *  Parameters    :
 *        RF_FRONT_ENDS: identify type of front-end
 *        DEVICE_NO: device number of front-end
 *        BOOLEAN: voltage polarisation is supported or not
 *        BOOLEAN: current polarisation is supported or not
 *        BOOLEAN: pulse polarisation is supported or not.
 *  Changes       : front-end structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        PARAMETER_ERROR: if device_no is illegal.
 *
 ******************************************************************************/
HDI_STATUS CORESetLnbSupportedModesXt (RF_FRONT_ENDS front_end,
    DEVICE_NO device_no, BOOLEAN voltage, BOOLEAN current, BOOLEAN pulse)
{
    ULONG rf_indx = 0;
    STATUS ret_status = NOT_OK;

    if (front_end != SATELLITE)
    {
        return FEATURE_NOT_SUPPORTED;
    }

    if ((voltage == FALSE) && (current == FALSE) && (pulse == FALSE))
    {
        return PARAMETER_ERROR;
    }

    if (device_no >= xc_num_sat_frontends)
    {
        return PARAMETER_ERROR;
    }

    /* configure the supported modes */
    ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device_no, &rf_indx);
    if(OK == ret_status)
    {
        if(xc_rf_frontends[rf_indx].prod.prod_device.dev_capability & CORE_SAT_DVB_S)
        {
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbVoltage = voltage;
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbCurrent= current;
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s.bLnbPulse= pulse;
        }
        if(xc_rf_frontends[rf_indx].prod.prod_device.dev_capability & CORE_SAT_DVB_S2)
        {
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbVoltage = voltage;
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbCurrent= current;
            xc_rf_frontends[rf_indx].fe_caps.satCaps.sat_fe_dvb_s2.bLnbPulse= pulse;
        }
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : CORESetRfRangeXt
 *  Description   : Drivers inform the Core of the tunning rate supported by
 *        a frontend module tuner.
 *
 *  Parameters    :
 *        RF_FRONT_ENDS: identify type of front-end
 *        DEVICE_NO: device number of front-end
 *        ULONG: minimun tuning frequency supported (units 1KHz).
 *        ULONG: naximun tuning frequency supported (units 1KHz).
 *  Changes       : front-end structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        PARAMETER_ERROR: if device_no is illegal.
 *
 ******************************************************************************/
HDI_STATUS CORESetRfRangeXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no,
    ULONG min_frequency, ULONG max_frequency)
{
    ULONG   rf_indx = 0;
    STATUS  ret_status = NOT_OK;

    if (front_end == SATELLITE)
    {
        if (device_no >= xc_num_sat_frontends)
        {
            return PARAMETER_ERROR;
        }
        ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device_no, &rf_indx);
        if(OK == ret_status)
        {
            xc_rf_frontends[rf_indx].fe_caps.satCaps.min_frequency = min_frequency;
            xc_rf_frontends[rf_indx].fe_caps.satCaps.max_frequency = max_frequency;
        }
    }
    else if (front_end == CABLE)
    {
        if (device_no >= xc_num_cable_frontends)
        {
            return PARAMETER_ERROR;
        }
        ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_CABLE, device_no, &rf_indx);
        if(OK == ret_status)
        {
            xc_rf_frontends[rf_indx].fe_caps.cableCaps.min_frequency = min_frequency;
            xc_rf_frontends[rf_indx].fe_caps.cableCaps.max_frequency = max_frequency;
        }
    }
    else if (front_end == TERRESTRIAL)
    {
        if (device_no >= xc_num_dtt_frontends)
        {
            return PARAMETER_ERROR;
        }
        ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_TERR, device_no, &rf_indx);
        if(OK == ret_status)
        {
            xc_rf_frontends[rf_indx].fe_caps.terrCaps.min_frequency = min_frequency;
            xc_rf_frontends[rf_indx].fe_caps.terrCaps.max_frequency = max_frequency;
        }
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : CORESetDemuxesXt
 *  Description   : Store the number of demultiplexer devices..
 *
 *  Parameters    :
 *        DEVICE_NO: number of demultiplexers.
 *  Changes       : demux structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        NOT_OK: if device_no is higher than expected.
 *
 ******************************************************************************/
HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes)
{
    ULONG loop_idx = 0;

    if (demuxes > XC_MAX_NUM_DEMUXES)
    {
        return NOT_OK;
    }

    xc_num_demuxes = demuxes;

    for (loop_idx = 0; loop_idx < xc_num_demuxes; loop_idx++)
    {
        xc_demuxes[loop_idx].demux_device.dev_state = DEVICE_UNALLOCATED;
        xc_demuxes[loop_idx].demux_device.dev_capability = 0;
        xc_demuxes[loop_idx].num_data_filters = 0;
        xc_demuxes[loop_idx].num_section_filters = 0;
        xc_demuxes[loop_idx].demux_device.dev_type = DEVICE_TYPE_DEMUX;
        xc_demuxes[loop_idx].demux_device.dev_no = (DEVICE_NO)loop_idx;
        xc_demuxes[loop_idx].clear_pid_supported = FALSE;
        xc_demuxes[loop_idx].clearing_pid_required = FALSE;
    }

    return OK;
}

#endif


/*******************************************************************************
 *
 *  Function Name    : ResetClearPidRequiredFlagForDemux
 *  Description      : Resets clearing_pid_required
 *
 *
 *  Parameters        : device_no
 *  Returns           : none
 *
 ******************************************************************************/
void ResetClearingPidRequiredFlagForDemux(DEVICE_NO device_no)
{
    xc_demuxes[device_no].clearing_pid_required = FALSE;
}

/*******************************************************************************
 *
 *  Function Name    : SetClearPidRequiredFlagForDemux
 *  Description      : Sets clearing_pid_required to TRUE
 *
 *
 *  Parameters        : device_no
 *  Returns           : none
 *
 ******************************************************************************/
void SetClearingPidRequiredFlagForDemux(DEVICE_NO device_no)
{
    xc_demuxes[device_no].clearing_pid_required = TRUE;
}

/*******************************************************************************
 *
 *  Function Name    : GetDemuxClearPidRequiredFlag
 *  Description      : This function provides clearing_pid_required flag value
 *
 *  Parameters        : device_no
 *  Returns           : Boolean
 *
 ******************************************************************************/
BOOLEAN GetDemuxClearingPidRequiredFlag(DEVICE_NO device_no)
{
    return(xc_demuxes[device_no].clearing_pid_required);
}

/*******************************************************************************
 *
 *  Function Name    : IsClearPidSupported
 *  Description         : Returns the Clear Pid Capabilty support based on the demux capability for
 *                             clearing the Pids and recording
 *
 *  Parameters        : device_no
 *  Returns             : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN IsClearPidSupported(DEVICE_NO device_no)
{
    BOOLEAN ret_val = FALSE;

    /* Clearing of Pids through HDISetConsumerPidsXt() should be only for Zapper,
      * since HDIDemuxUnrouteXt() is called for every channel change in case of PVR
      * wherein the Pids of the Previous Service gets cleared, unlike Zapper
     * But pids should be cleared in case of Pids change in PMT update in both PVR
     * and Zapper.
      */
    /*ULive01144812: For PVR, though Clearing of the pids happen on demux unroute. First HDISetConsumerPidsXt()
      *would be called and then HDIDemuxUnrouteXt().For Zapper HDISetConsumerPidsXt() would be called
      *to clear the pids
      */
    if((xc_demuxes[device_no].clear_pid_supported) && (xc_demuxes[device_no].clearing_pid_required == TRUE))
    {
        ret_val = TRUE;
    }

    return (ret_val);
}

#ifdef CDI
/*******************************************************************************
 *
 *  Function Name    : IsCacheMemoryAvailable
 *  Description      : Checks the requested cache size is available or not
 *
 *
 *  Parameters       : ULONG required_cache_size
 *
 *  Returns          : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN IsCacheMemoryAvailable(ULONG required_cache_size)
{
    ULONG   mem_mgr_size    = 0;
    BOOLEAN ret_value       = TRUE;

    mem_mgr_size = GetMemMgrRamSize(); /* HEAP_SIZE * 1024 */

    if(required_cache_size > mem_mgr_size)
    {
        ret_value = FALSE;
    }

    return(ret_value);
}

/*******************************************************************************
 *
 *  Function Name    : CalculateRequiredCacheSize
 *  Description      : Calculates the required cache size based on the demux group
 *                     capabilities reported by SHIM.
 *
 *  Parameters       : USHORT   num_demux_groups[IN]
 *                     DEMUX_GROUP_CAPABILITIES  *demux_group_caps[IN]
 *                     ULONG  *required_cache_size[OUT]
 *
 *  Returns          : none
 *
 ******************************************************************************/
static void CalculateRequiredCacheSize(USHORT   num_demux_groups,
                                        DEMUX_GROUP_CAPABILITIES  *demux_group_caps,
                                        ULONG  *required_cache_size)
{
    USHORT demux_grp_no = 0;
    USHORT demux_no     = 0;

    *required_cache_size = 0;

    for (; demux_grp_no < num_demux_groups; demux_grp_no++, demux_group_caps++ )
    {
        *required_cache_size +=  sizeof(DEMUX_GROUP_CAPABILITIES);
        *required_cache_size += (sizeof(DemuxInfo) * (demux_group_caps->num_demuxes));

        for(demux_no = 0; demux_no < demux_group_caps->num_demuxes; demux_no++)
        {
            *required_cache_size += sizeof(DEMUX_CAPABILITY_EX);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name    : RESCacheDemuxGroupDetails
 *  Description      : Cache the demux group capabilities reported by SHIM.
 *
 *
 *  Parameters       : ULONG required_cache_size
 *
 *  Returns          : TRUE/FALSE
 *
 ******************************************************************************/
static void RESCacheDemuxGroupDetails(USHORT   num_demux_groups, DEMUX_GROUP_CAPABILITIES  *demux_group_caps)
{
    DemuxInfo                   *demux_info         = NULL;
    DEMUX_GROUP_CAPABILITIES    *demux_cap          = NULL;
    ULONG                       required_cache_size = 0;
    USHORT                      demux_grp_no        = 0;
    USHORT                      demux_no            = 0;
    UBYTE                       *demux_cache_ptr    = NULL;

    CalculateRequiredCacheSize(num_demux_groups, demux_group_caps, &required_cache_size);

    if(TRUE == IsCacheMemoryAvailable(required_cache_size))
    {
        f_demux_group_cache_ptr = demux_cache_ptr = &memory_manager_ram[0];

        for (;demux_grp_no < num_demux_groups; demux_grp_no++ , demux_group_caps++)
        {
            demux_cap        = (DEMUX_GROUP_CAPABILITIES *)demux_cache_ptr;

            demux_cap->num_section_filters = demux_group_caps->num_section_filters;
            demux_cap->num_demuxes         = demux_group_caps->num_demuxes;
            demux_cache_ptr += sizeof(DEMUX_GROUP_CAPABILITIES);
            demux_cap->demux_info          = (DemuxInfo*)demux_cache_ptr;
            demux_cache_ptr += ((demux_group_caps->num_demuxes) * sizeof(DemuxInfo));
            for(demux_no = 0; demux_no < demux_group_caps->num_demuxes; demux_no++)
            {
                demux_info  = demux_group_caps->demux_info + demux_no;
                demux_cap->demux_info[demux_no].demux_no = demux_info->demux_no;
                demux_cap->demux_info[demux_no].capabilties_ex = (DEMUX_CAPABILITY_EX *)demux_cache_ptr;
                memcpy((void*)demux_cap->demux_info[demux_no].capabilties_ex,(void*)demux_info->capabilties_ex, sizeof(DEMUX_CAPABILITY_EX));
                demux_cache_ptr +=  sizeof(DEMUX_CAPABILITY_EX);
            }
        }
    }
    else
    {
        RESMGR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"RESCacheDemuxGroupDetails",
                 "FATAL ERROR!!!!!!!!!DEMUX_GROUP_CAPABILITIES size crossed the HEAP size "));
    }



}

/********************************************************************************
 *
 *  Function Name : CORESetDemuxGroupCapabilities
 *  Description   : Drivers inform the core of the capabilities of all demux group.
 *
 *
 *  Parameters    :
 *                  USHORT   num_demux_groups - Number of demux groups
 *                  DEMUX_GROUP_CAPABILITIES  *demux_group_caps
 *  Changes       :
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if num_demux_groups  is illegal.
 *  Note           :Partially implemented to support filter usage properly. Will get updated with NSR.
 ********************************************************************************/
HDI_STATUS CORESetDemuxGroupCapabilities(USHORT   num_demux_groups, DEMUX_GROUP_CAPABILITIES  *demux_group_caps)
{
    USHORT      demux_grp_no                = 0;
    USHORT      demux_no                    = 0;
    USHORT      total_num_demuxes           = 0;
    HDI_STATUS  ret_status                  = NOT_OK;
    DemuxInfo   *demux_info                 = NULL;
    BOOLEAN     hardware_crc                = FALSE;
    BOOLEAN     negative_filtering_support  = FALSE;

    if (num_demux_groups > XC_MAX_NUM_DEMUX_GROUPS || demux_group_caps == NULL)
    {
        return PARAMETER_ERROR;
    }

    RESCacheDemuxGroupDetails(num_demux_groups, demux_group_caps);

    xc_num_demux_groups = num_demux_groups;

    for (; demux_grp_no < num_demux_groups; demux_grp_no++, demux_group_caps++)
    {
    	 total_num_demuxes += demux_group_caps->num_demuxes;
        for(demux_no = 0; demux_no < demux_group_caps->num_demuxes; demux_no++)
        {
            demux_info = demux_group_caps->demux_info + demux_no;

            if(demux_info->capabilties_ex->capability & DMC_HARDWARE_CRC)
            {
                hardware_crc = TRUE;
            }
            if(demux_info->capabilties_ex->capability & DMC_SECTFILTER_NEGATIVE)
            {
                negative_filtering_support = TRUE;
            }
#ifndef ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE
#ifdef FEATURE_SWESP
            /* shouldn't share the virtual demux details to other components */
            if (demux_info->capabilties_ex->shared_decoder_support != TRUE)
#elif defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
            /* shouldn't share the reserved demux details to other components */
            if (demux_info->capabilties_ex->reserved_for_live_via_swtsp != TRUE)
#endif
#endif /* ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE */
            {
                ret_status = DBMAN_SetDemuxCapabilities( total_num_demuxes,
                                            demux_info->demux_no,
                                            demux_grp_no,
                                            demux_group_caps->num_section_filters,
                                            demux_info->capabilties_ex->num_section_filters,
                                            hardware_crc,
                                            negative_filtering_support);
            }
        }

    }

    xc_num_demuxes = total_num_demuxes;

    return ret_status;
}

#else
/*******************************************************************************
 *
 *  Function Name : CORESetDemuxCapabilitiesXt
 *  Description   : Drivers inform the core of the capabilities of a
 *                  demultiplexer device, including the number of PES data filters that
 *                  are available and whether descrambling is supported.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of the demultiplexer.
 *                  DEMUX_CAPABILITY: pointer to a structure detailling capabilities.
 *  Changes       : demux structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if device_no is illegal.
 *
 ******************************************************************************/
HDI_STATUS CORESetDemuxCapabilitiesXt(DEVICE_NO device_no, DEMUX_CAPABILITY *pcap)
{
    BOOLEAN             hardware_crc = FALSE;
    BOOLEAN             negative_filtering_support = FALSE;
    static USHORT       dmx_grp_total_filters = 0;
    UBYTE               loop_idx = 0;

    if (device_no >= xc_num_demuxes)
    {
        return PARAMETER_ERROR;
    }

    xc_demuxes[device_no].demux_device.dev_capability   = pcap->capability;
    xc_demuxes[device_no].num_data_filters              = pcap->num_data_filters;
    xc_demuxes[device_no].num_section_filters           = pcap->num_section_filters;
    xc_demuxes[device_no].pcr_pid                       = INVALID_PCR_PID;
    xc_demuxes[device_no].pcr_recovery_enabled          = FALSE;

    (void)HDIGetDemuxInputBufferSizeXt(device_no, &(xc_demuxes[device_no].input_buffer_size));

    /* Initialise core_connection pointers */
    for (loop_idx = 0; loop_idx < MAX_XCONN_SHARING_DEMUX; loop_idx++)
    {
        xc_demuxes[device_no].pcc[loop_idx] = NULL;
    }

    if (pcap->capability & DMC_HARDWARE_CRC)
    {
        hardware_crc = TRUE;
    }
    if (pcap->capability & DMC_SECTFILTER_NEGATIVE)
    {
        negative_filtering_support = TRUE;
    }

    /* If TRUE, driver supports clearing of the Component & PCR Pid
      * This will avoid the no AV issues, if any of the previous service
      * component/pcr pids matches with the new pids
      */
    if (pcap->capability & DMC_CLEAR_PID)
    {
        xc_demuxes[device_no].clear_pid_supported = TRUE;
    }

    XCSetDemuxLink((XC_DEMUX*)&(xc_demuxes[device_no]));
    /* For HDI boxes we will put all the demuxes in a single demux group */
      dmx_grp_total_filters += pcap->num_section_filters;

    /* Notify DBM with the capabilities of this demux and total number of demuxes */
    return(DBMAN_SetDemuxCapabilities(xc_num_demuxes, device_no, 0, dmx_grp_total_filters,
        pcap->num_section_filters, hardware_crc, negative_filtering_support));
}
#endif

/*******************************************************************************
 *
 *  Function Name : CORESetAVDecodersXt
 *  Description   : Drivers inform the core of the number of decoders available.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of decoder.
 *  Changes       : decoder structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  NOT_OK: if device_no is higher than expected.
 *
 ******************************************************************************/
HDI_STATUS CORESetAVDecodersXt (DEVICE_NO av_decoders)
{
    ULONG loop_idx;

    if (av_decoders > CORE_MAX_NUM_DECODERS)
    {
        return NOT_OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "CORESetAVDecodersXt",
                          "no of decoders: %u", av_decoders));

    xc_num_decoders = av_decoders;
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    /*Removed hard coding of number of decoders & resetting of decoder capability to 0*/
    for (loop_idx = 0; loop_idx < xc_num_decoders; loop_idx ++)
    {
        xc_decoders[loop_idx].cons.cons_device.dev_type = DEVICE_TYPE_DECODER;
        xc_decoders[loop_idx].cons.cons_device.dev_no = loop_idx;
        /*
         * Assume the decoders are capable of decoding both audio and video streams.
         * This is overridden when driver calls CORESetDecoderCapabilitiesXt
         */
        f_av_decoder_matrix[loop_idx][VIDEO_DECODER_INDEX] = RESOURCE_AVAILABLE;
        f_av_decoder_matrix[loop_idx][AUDIO_DECODER_INDEX] = RESOURCE_AVAILABLE;
    }

    for(; loop_idx < CORE_MAX_NUM_DECODERS; loop_idx++)
    {
        xc_decoders[loop_idx].cons.cons_device.dev_no = INVALID_DEVICE;
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CORESetDecoderCapabilitiesXt
 *  Description   : Drivers inform the core of the capabilities of an A/V
 *        decoder.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of decoder.
 *                  DECODER_CAPABILITY: pointer to structure detailing capabilities.
 *  Changes       : decoder structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if device_no is illegal
 *
 ******************************************************************************/
HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no,
    DECODER_CAPABILITY *capabilities)
{
#ifdef CDI
    HDISHIM_DECODER_DEVICE_CAP decoder_capability = {0};
#endif
    HDI_STATUS status = OK;

    if (device_no >= xc_num_decoders)
    {
        return PARAMETER_ERROR;
    }

    xc_decoders[device_no].cons.cons_device.dev_type = DEVICE_TYPE_DECODER;
    xc_decoders[device_no].cons.cons_device.dev_capability = capabilities->capability;
    if(capabilities->capability & DEC_VIDEO)
    {
        xc_decoders[device_no].cons.cons_device.dev_sub_type |= (ULONG)DEVICE_DECODER_VIDEO;
    }
    if(capabilities->capability & DEC_AUDIO)
    {
        xc_decoders[device_no].cons.cons_device.dev_sub_type |= (ULONG)DEVICE_DECODER_AUDIO;
    }

#ifdef CDI
    status = HDISHIMGetDecoderDeviceCapability(device_no, &decoder_capability);
    if(status == OK)
    {
        if(decoder_capability.features & DECODER_FEATURE_4K)
        {
            xc_decoders[device_no].cons.cons_device.dev_sub_type |= (ULONG)DEVICE_DECODER_4K;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CORESetDecoderCapabilitiesXt", "HDIGetDecoderDeviceCapabilty FAIL"));
    }
#endif

    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    /*Set decoder capabilities given by driver in a_decoder_matrix*/
    XCSetDecoderMatrix(device_no,capabilities->capability);

    return (status);
}


/*********************************************************************************
 *        RESOURCE MANAGEMENT FUNCTIONS
 *********************************************************************************/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CalculateIndexToRFArray
 *  Description   : To get the RF slot for USB/exteranl frontend
 *        .
 *
 *  Parameters    :ULONG sub_dev_type[IN]
 *                 UBYTE device_number[IN]
 *
 *  Changes       :
 *  Returns       :RF array index
 *
 ******************************************************************************/
static UBYTE CalculateIndexToRFArray(ULONG sub_dev_type,
                                        UBYTE device_number )
{
    UBYTE idx = 0;

    /*If device number is already in the  front-end array, return index*/
    for (idx = 0 ; idx < CORE_MAX_NUM_RF_FE; idx++)
    {
        if(( (xc_rf_frontends[idx].prod.prod_device.dev_no == device_number) &&
            (xc_rf_frontends[idx].prod.prod_device.dev_sub_type & sub_dev_type)) ||
            (xc_rf_frontends[idx].prod_dev_state == PROD_DEV_NOT_USED))
        {
            break;
        }
    }

    return (idx);

}

/*******************************************************************************
 *
 *  Function Name : GetNumberOfFrontendOfType
 *  Description   : To get the number of existing RF frontend of given type to
 *                  update the number of tuners with external tuners also.
 *
 *  Parameters    :ULONG sub_dev_type[IN]
 *
 *
 *  Changes       :
 *  Returns       :ULONG number of frontends
 *
 ******************************************************************************/
static ULONG GetNumberOfFrontendOfType(ULONG sub_dev_type)
{
    UBYTE idx = 0;
    ULONG num_fe = 0;

    for (idx=0 ; idx < CORE_MAX_NUM_RF_FE; idx++)
    {
        if(xc_rf_frontends[idx].prod.prod_device.dev_sub_type & sub_dev_type)
        {
            num_fe++;
        }
    }
    return num_fe;
}

/*******************************************************************************
 *
 *  Function Name : UpdateNumberOfTuners
 *  Description   : Update the number of Frontends based the external tuner
 *                  plug-in & plug out.
 *
 *  Parameters    :ULONG event[IN]
 *                 ULONG sub_dev_type[IN]
 *                 UBYTE idx [IN]
 *
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/
static void UpdateNumberOfTuners(ULONG event, ULONG sub_dev_type, UBYTE idx)
{
    switch(sub_dev_type)
    {
        case DEVICE_TUNER_SAT:
        if (event  == DEVICE_EVENT_PLUGGED)
        {
            if (idx == xc_core_num_sat_frontends)
            {
                xc_core_num_sat_frontends++;
            }
            xc_core_num_connected_sat_frontends++;
        }
        else
        {
            xc_core_num_connected_sat_frontends--;
        }
        break;
        case DEVICE_TUNER_CABLE:
        if (event  == DEVICE_EVENT_PLUGGED)
        {
            if (idx == GetNumberOfFrontendOfType(DEVICE_TUNER_SAT) + xc_core_num_cable_frontends)
            {
                xc_core_num_cable_frontends++;
            }
            xc_core_num_connected_cable_frontends++;
        }
        else
        {
            xc_core_num_connected_cable_frontends--;
        }
        break;
        case DEVICE_TUNER_TERR:
        if (event  == DEVICE_EVENT_PLUGGED)
        {
            if (idx == GetNumberOfFrontendOfType(DEVICE_TUNER_SAT) + GetNumberOfFrontendOfType(DEVICE_TUNER_CABLE) + xc_core_num_dtt_frontends)
            {
                xc_core_num_dtt_frontends++;
            }
            xc_core_num_connected_dtt_frontends++;
        }
        else
        {
            xc_core_num_connected_dtt_frontends--;
        }
        break;
        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateRFArray
 *  Description   : Update the RF array with the external tuner details
 *
 *
 *  Parameters    :ULONG event[IN]
 *                 ULONG sub_dev_type[IN]
 *                 UBYTE idx [IN]
 *
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/
void UpdateRFArray(SVM_PL_EXTERNAL_FRONTEND_UPDATE *info, ULONG sub_dev_type)
{
    UBYTE idx = 0xFF;

    idx = CalculateIndexToRFArray(sub_dev_type, info->tuner_no);

    if (idx < CORE_MAX_NUM_RF_FE)
    {
        /* update the external frontend array with the tuner info*/
        xc_rf_frontends[idx].prod.prod_device.dev_sub_type = sub_dev_type;
        xc_rf_frontends[idx].prod.prod_device.dev_no = info->tuner_no;
        xc_rf_frontends[idx].prod.prod_device.dev_capability |= info->tuner_mode;
        if(sub_dev_type == (ULONG)DEVICE_TUNER_SAT)
        {
            xc_rf_frontends[idx].fe_caps.satCaps.min_frequency = info->min_freq;
            xc_rf_frontends[idx].fe_caps.satCaps.max_frequency = info->max_freq;
        }
        else if(sub_dev_type ==(ULONG)DEVICE_TUNER_CABLE)
        {
            xc_rf_frontends[idx].fe_caps.cableCaps.min_frequency = info->min_freq;
            xc_rf_frontends[idx].fe_caps.cableCaps.max_frequency = info->max_freq;
        }
        else if(sub_dev_type ==(ULONG)DEVICE_TUNER_TERR)
        {
            xc_rf_frontends[idx].fe_caps.terrCaps.min_frequency = info->min_freq;
            xc_rf_frontends[idx].fe_caps.terrCaps.max_frequency = info->max_freq;
        }
        xc_rf_frontends[idx].prod_dev_state = ((info->event == DEVICE_EVENT_PLUGGED)? PROD_DEV_EXT_CONNECTED: PROD_DEV_EXT_DISCONNECTED);

        /*override the fuction pointers that were initted when svm came up*/
        xc_rf_frontends[idx].prod.config_before_demux_init = XCFrontendConfigBeforeDemuxInit;
        xc_rf_frontends[idx].prod.config_after_demux_init = XCFrontendConfigAfterDemuxInit;

        UpdateNumberOfTuners(info->event, sub_dev_type, idx);

    }

}

/*******************************************************************************
 *
 *  Function Name : AddAllExternalProducersInDemuxLink
 *  Description   : Add external tuners to the demux link for the given demux
 *
 *
 *  Parameters    :XC_DEMUX * pdemux [IN]
 *
 *  Changes       : Demux Link
 *  Returns       :none
 *
 ******************************************************************************/
static void AddAllExternalProducersInDemuxLink( XC_DEMUX * pdemux)
{
    UBYTE       idx = 0;
    USHORT      prod_cnt = 0;

     for(idx = 0; idx < MAX_PRODUCERS; idx++)
    {
        if(pdemux->demux_link.prod_devices[idx] == NULL)
        {
            prod_cnt = idx;
            break;
        }
    }
    for (idx=0 ; idx < CORE_MAX_NUM_RF_FE; idx++)
    {
        if(prod_cnt < MAX_PRODUCERS)
        {
            if(xc_rf_frontends[idx].prod_dev_state == PROD_DEV_NOT_USED)
            {
                xc_rf_frontends[idx].prod.prod_device.dev_type = DEVICE_TYPE_PLUGGABLE_TUNER;
                pdemux->demux_link.prod_devices[prod_cnt] = &(xc_rf_frontends[idx].prod.prod_device);
                prod_cnt++;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateDemuxLink
 *  Description   : Update the Demux link with the external tuner
 *
 *
 *  Parameters    :
 *
 *  Changes       : Demux Link
 *  Returns       :none
 *
 ******************************************************************************/
void UpdateDemuxLink(void)
{
    UBYTE idx = 0;

    for (idx = 0; idx < xc_num_demuxes; idx++)
    {
        if(xc_demuxes[idx].demux_device.dev_capability & DMC_HDPLAYBACK)
        {
            AddAllExternalProducersInDemuxLink((XC_DEMUX*)&(xc_demuxes[idx]));
        }
    }
}
#endif /* ENABLE_USB_FRONTEND_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : XCGetProducerAvailability
 *  Description   : Request the availability of a producer, saying
 *                  producer type through the XLOCATOR and the device number.
 *
 *  Parameters    :
 *                  XLOCATOR*: pointer to an XLOCATOR with producer type.
 *                  DEVICE_NO: device number of producer whose availability is requested.
 *  Changes       : None.
 *  Returns       :
 *                  RES_AVAILABILITY: availability of the resouce.
 *
 ******************************************************************************/
RES_AVAILABILITY XCGetProducerAvailability(const XLOCATOR *src_cfg, DEVICE_NO device, PRODUCER_DEV_TYPE device_type)
{
    CORE_DEVICE_STATE availability = DEVICE_ALLOCATED;
    RES_AVAILABILITY res_avail = RES_ALLOCATED;
    ULONG dev_indx = 0;
    STATUS ret_status = NOT_OK;

    switch(src_cfg->type.event.tag & 0xF0)
    {
        /* GET - IP  CQ1134276 */
        case XLOCATOR_TYPE_EVENT_DVB_SI:
        switch(device_type)
        {
            case PDT_SATFRONTEND:
                ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device, &dev_indx);
                if(OK == ret_status)
                {
                    availability = xc_rf_frontends[dev_indx].prod.prod_device.dev_state;
                }
            break;

            case PDT_CABLEFRONTEND:
                ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_CABLE, device, &dev_indx);
                if(OK == ret_status)
                {
                    availability =  xc_rf_frontends[dev_indx].prod.prod_device.dev_state;
                }
            break;

            case PDT_DTTVFRONTEND:
                ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_TERR, device, &dev_indx);
                if(OK == ret_status)
                {
                    availability =  xc_rf_frontends[dev_indx].prod.prod_device.dev_state;
                }
            break;

            case PDT_IPFRONTEND:
                availability = xc_ip_frontends[device].prod.prod_device.dev_state;
            break;

            case PDT_MEMORYFRONTEND:
            availability = xc_mem_frontends[device].prod.prod_device.dev_state;
            break;

            default:
            break;
        }
        break;

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        case XLOCATOR_TYPE_IP_PROGRAM:
#else
        case XLOCATOR_TYPE_IP_VOD:
#endif
#ifdef ENABLE_NWFILE_PLAYBACK
        /*CR01471357*/
        if( src_cfg->type.event.tag == XLOCATOR_TYPE_IP_PROGRAM_URI )
        {

            availability = xc_mem_frontends[device].prod.prod_device.dev_state;

        }
        else
#endif
        {
            availability = xc_ip_frontends[device].prod.prod_device.dev_state;
        }

        break;

        case XLOCATOR_TYPE_FILE:
        availability = xc_play_files[device].prod.prod_device.dev_state;
        break;

        default:
        availability = DEVICE_ALLOCATED;    /* we shouldn't reach this point */
        break;
    }

    ConvertDeviceStateToResAvailability(availability, &res_avail);

    return (res_avail);

    /* Note: this must be changed in the future if we add other kind
    of front-ends */
}


/*******************************************************************************
 *
 *  Function Name : XCGetDemuxAvailability
 *  Description   : Request the availability of a demultiplexer, saying
 *                  the device number.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of demux whose availability is requested.
 *  Changes       : None.
 *  Returns       :
 *                  RES_AVAILABILITY: availability of the demux.
 *
 ******************************************************************************/
RES_AVAILABILITY XCGetDemuxAvailability(DEVICE_NO device)
{
    RES_AVAILABILITY res_avail = RES_ALLOCATED;

    ConvertDeviceStateToResAvailability(xc_demuxes[device].demux_device.dev_state, &res_avail);
    return(res_avail);
}

/*******************************************************************************
 *
 *  Function Name : XCGetDemuxCapability
 *  Description   : Request the capability of a demultiplexer, saying
 *                  the device number.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of demux whose capability is requested.
 *  Changes       : None.
 *  Returns       :
 *                  ULONG: capability of the demux.
 *
 ******************************************************************************/
ULONG XCGetDemuxCapability(DEVICE_NO device)
{
    return(xc_demuxes[device].demux_device.dev_capability);
}

/*******************************************************************************
 *  Function Name : XCSetContextAVComponentEnable
 *  Description   : Sets the component enable state for the current decoder on the context
 *  Parameters    : [IN]CONTEXT_ID: context_id
 *                  [OUT]:NONE
 *  Returns       : None
 *
 ******************************************************************************/
void XCSetContextAVComponentEnable(CONTEXT_ID context_id)
{
    CONTEXT *context_data = NULL;
    STATUS status = NOT_OK;

    status = CONTEXT_GetContextByID(context_id, &context_data);
    if (status == OK)
    {
        if (context_data->component_context.comp_enable == COMPONENT_ENABLED)
        {
            xc_decoders[context_data->decoder_context.decoder_no].modules[CT_AUDIO]->api_component_enabled = TRUE;
            xc_decoders[context_data->decoder_context.decoder_no].modules[CT_VIDEO]->api_component_enabled = TRUE;
        }
        else if (context_data->component_context.comp_enable == COMPONENT_DISABLED)
        {
            xc_decoders[context_data->decoder_context.decoder_no].modules[CT_AUDIO]->api_component_enabled = FALSE;
            xc_decoders[context_data->decoder_context.decoder_no].modules[CT_VIDEO]->api_component_enabled = FALSE;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : XCGetConsumerAvailability
 *  Description   : Request the availability of a consumer saying
 *                  consumer type through the XLOCATOR and the device number. In the case
 *                  of a decoder, the device number is in the XLOCATOR, in the case of null-consumer
 *                  and record-file, it gets an AVAILABLE item and otherwise a CONFIGURED.
 *                  In all the cases, in the case of a resource AVAILABLE or CONFIGURED, the
 *                  device number is written in the output parameter device_no.
 *
 *  Parameters    :
 *                  XLOCATOR*: pointer to an XLOCATOR with consumer type.
 *                  DEVICE_NO*: device number of consumer whose availability is requested.
 *  Changes       : None.
 *  Returns       :
 *                  RES_AVAILABILITY: availability of the resouce.
 *
 ******************************************************************************/
RES_AVAILABILITY XCGetConsumerAvailability(CORE_CONNECTION *pcc, DEVICE_NO *device_no, CONSUMER_DEV_TYPE *cons_dev_type)
{
    ULONG i;
    CORE_DEVICE_STATE availability = DEVICE_ALLOCATED;
    BOOLEAN context_avail = FALSE;
    DECODER_CONTEXT dec_context;
    CONTEXT *pContext = NULL;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XLOCATOR *dest_cfg = &(pcc->dest_cfg);
    RES_AVAILABILITY res_avail = RES_ALLOCATED;
    DECODER_TYPE decoder_type = DECODER_TYPE_DEFAULT;
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
#ifdef ENABLE_XTV_SUPPORT
    XCONN_EXT_INFO ext_info;
#endif /* ENABLE_XTV_SUPPORT */
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */

    memset(&dec_context, 0x00, sizeof(DECODER_CONTEXT));

    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            for (i=0; i < XC_MAX_NUM_RECORD_FILES; i++)
            {
                if (xc_record_files[i].cons.cons_device.dev_state == DEVICE_CONFIGURED)
                {
                    *device_no = i;        /* output device_no of configured file */
                    availability = DEVICE_CONFIGURED;
                }
                if (xc_record_files[i].cons.cons_device.dev_state == DEVICE_UNALLOCATED)
                {
                    *device_no = i;        /* output device_no of available file */
                    availability = DEVICE_UNALLOCATED;
                break;    /* we don't need to carry on */
                }
            }
            *cons_dev_type = CDT_FILE;
        break;

        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        case XLOCATOR_TYPE_DECODER:
            /* This is to keep backward compatibility. Can be removed once Context based EPGE is ready*/
            *device_no = 0;
            *cons_dev_type = CDT_DECODER;
            CONTEXT_GetDefaultContext(&pContext);

            if(pContext != NULL)
            {
                context_id = pContext->context_id;
            }
            else
            {
                break;
            }

        case XLOCATOR_TYPE_CONTEXT:
            if((pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)||
               (pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)||
               (pcc->conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK)||
               (pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
            {
#ifdef ENABLE_MEDIA_GATEWAY
                context_id = dest_cfg->type.context.context_id;

                /*Check whether context id has an xconnection already associated with it*/
                context_avail = CONTEXT_GetAvailability(context_id);

                if((TRUE == context_avail) || (pcc->xconnection == CONTEXT_GetXconnection(context_id)))
                {
                    CONTEXT_SetXconnection(context_id, pcc->xconnection);

                    for (i=0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
                    {
                        if (xc_network_consumers[i].cons.cons_device.dev_state == DEVICE_CONFIGURED)
                        {
                            *device_no = i;        /* output device_no of configured file */
                            availability = DEVICE_CONFIGURED;
                        }
                        if (xc_network_consumers[i].cons.cons_device.dev_state == DEVICE_UNALLOCATED)
                        {
                            *device_no = i;        /* output device_no of available file */
                            availability = DEVICE_UNALLOCATED;
                            break;    /* we don't need to carry on */
                        }
                    }
                    *cons_dev_type = CDT_DRM_TO_NETWORK;
                }
#endif /* ENABLE_MEDIA_GATEWAY */
            }
            else
            {
                if(context_id == CONTEXT_ID_INVALID)
                {
                    *device_no = 0;

                    context_id = dest_cfg->type.context.context_id;
                }

                /*Check whether context id has an xconnection already associated with it*/
                context_avail = CONTEXT_GetAvailability(context_id);

                if(TRUE == context_avail)
                {
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
#ifdef ENABLE_XTV_SUPPORT
                    memset((void*)&ext_info, 0, sizeof(XCONN_EXT_INFO));
                    memcpy(&ext_info.INFO.decoder_type_info.src_locator, &pcc->src_cfg, sizeof(XLOCATOR));
                    if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
                    {
                        if(OK != X48_GetXconnExtendedInfo(pcc->xconnection, DECODER_EXT_INFO, &ext_info))
                        {
                            break;
                        }
                         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCGetConsumerAvailability",
                                    "dec type request : %d", ext_info.INFO.decoder_type_info.decoder_type));
                    }
                    else
                    {
                        if(OK != X48_GetXconnExtendedInfo(XCONNECTION_INVALID, DECODER_EXT_INFO, &ext_info))
                        {
                            break;
                        }
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCGetConsumerAvailability",
                                    "dec type request : %d", ext_info.INFO.decoder_type_info.decoder_type));
                    }
                    decoder_type = ext_info.INFO.decoder_type_info.decoder_type;

#endif /* ENABLE_XTV_SUPPORT */
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */
                    if(OK == XCGetAudioVideoDecoders(context_id, &dec_context, decoder_type))
                    {
                        if(OK == XCGetAvailableDecoder(device_no, decoder_type))
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCGetConsumerAvailability",
                            "device_no: %u audio_dec:%u video_dec:%u", *device_no,dec_context.audio_decoder_nr[0],dec_context.video_decoder_nr[0]));
                            availability = DEVICE_UNALLOCATED;

                            /*Update decoder info in context store*/
                            dec_context.decoder_no = *device_no;
                            CONTEXT_UpdateDecoderContext(context_id, &dec_context);
                            /*Update xconnection in context store*/
                            CONTEXT_SetXconnection(context_id,pcc->xconnection);
                            XCSetContextAVComponentEnable(context_id);
                        }
                        else
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCGetConsumerAvailability","XCGetAvailableDecoder returned NOT_OK"));
                            /*Since allocating decoder device failed, reset corresponding entries in f_av_decoder_matrix*/
                            XCResetDecoderMatrix(dec_context.audio_decoder_nr[0],dec_context.video_decoder_nr[0]);
                        }
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetConsumerAvailability","No decoders available"));
                    }
                }
                /*ULive01715041:Handling PIP feature with common xconnection enhancement feature*/
                else
                {
                    if(pcc->xconnection == CONTEXT_GetXconnection(context_id))
                    {
                        if(OK == CONTEXT_GetContextByID(context_id, &pContext))
                        {
                            *device_no = pContext->decoder_context.decoder_no;
                        availability = DEVICE_UNALLOCATED;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetConsumerAvailability",
                        "Setting availability to UNALLOCATED as xconn:%d & Context id:%d are same",
                        pcc->xconnection,dest_cfg->type.context.context_id));
                    }
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetConsumerAvailability",
                    "Context id:%d has xconnection already associated",
                    dest_cfg->type.context.context_id));
                    }
                }
                *cons_dev_type = CDT_DECODER;
            }
        break;

        case XLOCATOR_TYPE_UNSPECIFIED:        /* Null consumer */
            for (i=0; i < XC_MAX_NUM_NULL_CONSUMERS; i++)
            {
                if (xc_null_consumers[i].cons.cons_device.dev_state == DEVICE_CONFIGURED)
                {
                    *device_no = i;        /* output device_no of configured file */
                    availability = DEVICE_CONFIGURED;
                }
                if (xc_null_consumers[i].cons.cons_device.dev_state == DEVICE_UNALLOCATED)
                {
                    *device_no = i;        /* output device_no of available file */
                    availability = DEVICE_UNALLOCATED;
                    break; /* we don't need to carry on */
                }
            }
            *cons_dev_type = CDT_UNSPECIFIED;
        break;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* NULL destination used for XCONNTYPE_LDAI_SCD which needs PESFILTER_CONSUMER */
        case XLOCATOR_TYPE_NULL:
            if (pcc->conn_type == XCONNTYPE_LDAI_SCD)
            {
                for (i=0; i < XC_MAX_PESFILTER_CONSUMERS; i++)
                {
                    if (xc_pesfilter_consumers[i].cons.cons_device.dev_state == DEVICE_CONFIGURED)
                    {
                        *device_no = i;        /* output device_no of configured file */
                        availability = DEVICE_CONFIGURED;
                    }
                    if (xc_pesfilter_consumers[i].cons.cons_device.dev_state == DEVICE_UNALLOCATED)
                    {
                        *device_no = i;        /* output device_no of available file */
                        availability = DEVICE_UNALLOCATED;
                        break; /* we don't need to carry on */
                    }
                }
                *cons_dev_type = CDT_PES_FILTER;
            }
        break;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        default:
        break;
    }

    ConvertDeviceStateToResAvailability(availability, &res_avail);
    return (res_avail);
}

XC_PRODUCER* XCGetProdBySrcTypeAndProdNo(const XLOCATOR *src_cfg,
                                         PRODUCER_DEV_TYPE prod_hdi_type,
                                         DEVICE_NO device_no)
{
    XC_PRODUCER *pprod;

    switch (src_cfg->type.event.tag & 0xF0)
    {
        /* GET - IP  CQ1134276 */
        case XLOCATOR_TYPE_EVENT_DVB_SI:
            XCGetProducerByProdNo(device_no, prod_hdi_type, &pprod);
            break;

#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        case XLOCATOR_TYPE_IP_PROGRAM:
#else
        case XLOCATOR_TYPE_IP_VOD:
#endif
#ifdef ENABLE_NWFILE_PLAYBACK
            if( src_cfg->type.event.tag == XLOCATOR_TYPE_IP_PROGRAM_URI )
            {
                {
                    pprod = &xc_mem_frontends[device_no].prod;
                }
            }
            else
#endif
            {
                pprod = &xc_ip_frontends[device_no].prod;
            }
            break;

        case XLOCATOR_TYPE_FILE:
            pprod = &xc_play_files[device_no].prod;
            break;

        default:
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCGetProdBySrcTypeAndProdNo",
                              "src_type 0x%X, prod_hdi_type %d, prod_devno %u not supported !!!",
                              src_cfg->type.event.tag, prod_hdi_type, device_no));
            break;
    }

    return pprod;
}

/*******************************************************************************
 *
 *  Function Name : XCGetProducer
 *  Description   : Request that the producer whose device number
 *                  is given as parameter is linked to the CORE_CONNECTION given also
 *                  as parameter. XLOCATOR info is stored in the producer and
 *                  producer.pcc pointer is also updated (double linked). If the resource is already
 *                  configured by other pending xconnection, provide a pointer to that
 *                  pending xconnection.
 *
 *  Parameters    :
 *                  XLOCATOR*: pointer to an XLOCATOR with producer type.
 *                  DEVICE_NO: device number of producer whose pointer is requested.
 *                  CORE_CONNECTION*: pointer to link the producer with.
 *                  BOOLEAN *: Say if resource was configured by other pending xconn.
 *                  CORE_CONNECTION *: pending xconn that configured this resource in the case of
 *                  configured=TRUE.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCGetProducer(const XLOCATOR *src_cfg, DEVICE_NO device, PRODUCER_DEV_TYPE dev_type, CORE_CONNECTION *pcc,
                   BOOLEAN *configured, CORE_CONNECTION **old_owner)
{

    XCGetLock();

    pcc->pprod = XCGetProdBySrcTypeAndProdNo(src_cfg, dev_type, device);

    /* Load XLOCATOR info in XC_PRODUCER and CORE_CONNECTION fields */
    XCLoadXLocatorInProducer(pcc->pprod, src_cfg, pcc->conn_id);
    XCLoadXLocatorInCoreConn(pcc, src_cfg);

    /* Check if this resource was previously configured by other xconnection */
    if (pcc->pprod->prod_device.dev_state == DEVICE_CONFIGURED)
    {
        *configured = TRUE;
        *old_owner = pcc->pprod->pcc[NOT_SHARED_INDEX];
    }
    else
    {
        *configured = FALSE;
    }

    /* We don't update the pcc backpointer in producer
    because if it was previously configured, the resource still needs
    to be freed from the previous xconnection */

    /* Note: this must be changed in the future if we add other kind
    of front-ends */

    XCFreeLock();

}

/*CQ1489956-Implementation of Multi-switch handling in Core for TrueVision project*/
/*******************************************************************************
 *
 *  Function Name : XCGetProducerByProdNo
 *  Description   : To get the producer pointer with producer no
 *
 *  Parameters    : [IN]  device, dev_type
 *                  [OUT] pprod
 *
 *  Changes       : pprod.
 *  Returns       : void
 *
 ******************************************************************************/
void XCGetProducerByProdNo(DEVICE_NO device, PRODUCER_DEV_TYPE dev_type, XC_PRODUCER **pprod)
{
    ULONG  rf_indx = 0;
    STATUS ret_status = NOT_OK;

    switch(dev_type)
    {
        case PDT_SATFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_SAT, device, &rf_indx);
            if(OK == ret_status)
            {
                *pprod = &xc_rf_frontends[rf_indx].prod;
            }
        break;

        case PDT_CABLEFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_CABLE, device, &rf_indx);
            if(OK == ret_status)
            {
                *pprod = &xc_rf_frontends[rf_indx].prod;
            }
        break;

        case PDT_DTTVFRONTEND:
            ret_status = GetRFDeviceIndex((ULONG)DEVICE_TUNER_TERR, device, &rf_indx);
            if(OK == ret_status)
            {
                *pprod = &xc_rf_frontends[rf_indx].prod;
            }
        break;

        case PDT_IPFRONTEND:
                *pprod = &xc_ip_frontends[device].prod;
        break;

        case PDT_MEMORYFRONTEND:
                *pprod = &xc_mem_frontends[device].prod;
        break;

        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCGetNwProducerSubTypeByXconn
 *  Description   : Gives producer subtype if any for the xconnection given as
 *                  the parameter
 *
 *  Parameters    : [IN]  xconnection
 *                  [OUT] NWF_PLAYBACK_TYPE *nw_prod_sub_type: producer sub type
 *                                                         (memory frontend)
 *  Changes       : nw_prod_sub_type.
 *  Returns       : status OK:     If the producer subtype is available
 *                            NOT_OK: If the producer subtype is not available
 *
 ******************************************************************************/
STATUS XCGetNwProducerSubTypeByXconn(XCONNECTION xconnection, NWF_PLAYBACK_TYPE *nw_prod_sub_type)
{
    CORE_CONNECTION *pcc = NULL;
    XC_IP_PRODUCER *ip_prod = NULL;
    STATUS status = NOT_OK;

    if(XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if(pcc->pprod != NULL )
        {
            if( pcc->pprod->selected_fe == PDT_MEMORYFRONTEND)
            {
                ip_prod = (XC_IP_PRODUCER *)pcc->pprod;
                *nw_prod_sub_type = ip_prod->GetProducerSubtype(ip_prod);

                status = OK;
            }
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCGetNwProducerSubTypeByXconn
 *  Description   : Gives producer subtype if any for the xconnection given as
 *                  the parameter
 *
 *  Parameters    : [IN]  CORE_CONNECTION *pcc
 *                  [OUT] NWF_PLAYBACK_TYPE *nw_prod_sub_type: producer sub type
 *                                                         (memory frontend)
 *  Changes       : nw_prod_sub_type.
 *  Returns       : status OK:     If the producer subtype is available
 *                            NOT_OK: If the producer subtype is not available
 *
 ******************************************************************************/
STATUS XCGetNwProducerSubType(CORE_CONNECTION *pcc, NWF_PLAYBACK_TYPE *nw_prod_sub_type)
{
    XC_IP_PRODUCER *ip_prod = NULL;
    STATUS status = NOT_OK;

    if( pcc->pprod != NULL )
    {
        if(pcc->pprod->selected_fe == PDT_MEMORYFRONTEND)
        {
            ip_prod = (XC_IP_PRODUCER *)pcc->pprod;
            *nw_prod_sub_type = ip_prod->GetProducerSubtype(ip_prod);

            status = OK;
        }
    }

    return status;
}

/* GET - IP  CQ1134276 */
/*******************************************************************************
 *
 *  Function Name : XCGetIPProducerSubType
 *  Description   : Gives producer subtype if any for the xconnection given as
 *                        the parameter
 *
 *  Parameters    : [IN]  CORE_CONNECTION *pcc
 *                         [OUT] NWF_PLAYBACK_TYPE *nw_prod_sub_type: producer sub type
 *                                                         (memory frontend)
 *  Changes       : nw_prod_sub_type.
 *  Returns         : OK:     If the producer subtype is available
 *                        NOT_OK: If the producer subtype is not available
 *
 ******************************************************************************/
STATUS XCGetIPProducerSubType(CORE_CONNECTION *pcc, NWF_PLAYBACK_TYPE *nw_prod_sub_type)
{
    XC_IP_PRODUCER *ip_prod = NULL;
    STATUS status = NOT_OK;

    if( pcc->pprod != NULL )
    {
        if(pcc->pprod->selected_fe == PDT_IPFRONTEND)
        {
            ip_prod = (XC_IP_PRODUCER *)pcc->pprod;
            *nw_prod_sub_type = ip_prod->GetProducerSubtype(ip_prod);

            status = OK;
        }
    }

    return status;
}
/* GET - IP  CQ1134276 */

/*******************************************************************************
 *
 *  Function Name : XCGetDemux
 *  Description   : Request a pointer to the demux whose device number
 *                  is given as parameter.
 *
 *  Parameters    :
 *                  CORE_CONNECTION*: pointer to the xconn structure to link the demux.
 *                  DEVICE_NO: device number of demux whose pointer is requested.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCGetDemux(DEVICE_NO device, CORE_CONNECTION *pcc)
{
    XCGetLock();

    if((XCONNTYPE_PLAY_DRM_TO_NETWORK != pcc->conn_type)&&(XCONNTYPE_PLAY_TO_VERTICAL_DEVICE != pcc->conn_type))
    {

    /* Init CORE_CONNECTION demux pointer */
    pcc->pdemux = &xc_demuxes[device];

   /* CR 1273069 - IP PVR - Demux Sharing support */
    /* back pointer to CORE_CONNECTION in demux */

    pcc->pdemux->pcc[NOT_SHARED_INDEX]= pcc;

   }
   else
   {
        pcc->pdemux = NULL;
   }


    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCGetConsumer
 *  Description   : Request that the consumer whose device number
 *                  is given as parameter is linked to the CORE_CONNECTION given also
 *                  as parameter. XLOCATOR info is stored in the consumer and
 *                  consumer.pcc pointer is also updated (double linked). If the resource is already
 *                  configured by other pending xconnection, provide a pointer to that
 *                  pending xconnection.
 *
 *  Parameters    :
 *                  XLOCATOR*: pointer to an XLOCATOR with consumer type.
 *                  DEVICE_NO: device number of consumer whose pointer is requested.
 *                  CORE_CONNECTION*: pointer to link the consumer with.
 *                  BOOLEAN *: Say if resource was configured by other pending xconn.
 *                  CORE_CONNECTION *: pending xconn that configured this resource in the case of
 *                  configured=TRUE.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCGetConsumer(const XLOCATOR *dest_cfg, DEVICE_NO device, CORE_CONNECTION *pcc,
                   BOOLEAN *configured, CORE_CONNECTION **old_owner)
{
    XCGetLock();

    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            pcc->pcons = &xc_record_files[device].cons;
            break;
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        case XLOCATOR_TYPE_CONTEXT:
            pcc->pcons = XCGetContextConsumer(dest_cfg->type.context.context_id, device, pcc);
            break;

        case XLOCATOR_TYPE_UNSPECIFIED:
            pcc->pcons = &xc_null_consumers[device].cons;
            break;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* NULL destination used for XCONNTYPE_LDAI_SCD which needs PESFILTER_CONSUMER */
        case XLOCATOR_TYPE_NULL:
            if (pcc->conn_type == XCONNTYPE_LDAI_SCD)
            {
                pcc->pcons = &xc_pesfilter_consumers[device].cons;
            }
            break;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        default:
            break;
    }

    /* Load XLOCATOR info in XC_CONSUMER fields */
    XCLoadXLocatorInConsumer(pcc->pcons,dest_cfg);

    /* Check if this resource was previously configured by other xconnection */
    if (pcc->pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        *configured = TRUE;
        *old_owner = pcc->pcons->pcc;
    }
    else
    {
        *configured = FALSE;
    }

    /* Update CORE_CONNECTION pointer in consumer with new xconnection */
    pcc->pcons->pcc = pcc;

    XCFreeLock();
}

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : XCGetDummyConsumer
 *  Description   : Request that the dummy consumer consumer is linked to the CORE_CONNECTION given also
 *                  as parameter. pcc pointer is also updated (double linked).
 *
 *  Parameters    :
 *                  CORE_CONNECTION*: pointer to link the consumer with.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/

void XCGetDummyConsumer(CORE_CONNECTION *pcc)
{
    ULONG i;
    XCGetLock();

    for (i=0; i < XC_MAX_NUM_DUMMY_CONSUMER; i++)
    {
        if (xc_dummy_consumers[i].cons_device.dev_state == DEVICE_UNALLOCATED)
        {
            pcc->pcons = &xc_dummy_consumers[i];;
            break;    /* we don't need to carry on */
        }
    }
    /* Update CORE_CONNECTION pointer in consumer with new xconnection */
    pcc->pcons->pcc = pcc;

    XCFreeLock();
}
#endif /* ENABLE_SYNC_AND_GO */


/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfSatFrontends
 *  Description   : Request number of satellite frontends.
 *
 *  Parameters    : None
 *  Changes       : CQ855711.
 *  Returns       :
 *                  DEVICE_NO: number of satellite frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfSatFrontends(void)
{
    return(xc_core_num_sat_frontends);
}

/* CQ ULive01254225 Allow Engine to dynamically configure the number of tuners set with CORE*/
/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfFrontendsFromDriver
 *  Description   : Request number of frontends from driver.
 *
 *  Parameters    : frontend_type
 *  Changes       : CQ 01254225.
 *  Returns       :
 *                  DEVICE_NO: number of frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfFrontendsSetByDriver(PRODUCER_DEV_TYPE  prod_type)
{
    DEVICE_NO num_tuners = 0;

    switch(prod_type)
        {
             case PDT_SATFRONTEND:
            num_tuners = xc_num_sat_frontends;
                break;
             case PDT_CABLEFRONTEND:
            num_tuners = xc_num_cable_frontends;
                break;
             case PDT_MEMORYFRONTEND:  /* lint -fallthrough */
            num_tuners = xc_core_num_nwf_frontends;
                break;
             case PDT_IPFRONTEND:  /* lint -fallthrough */
            num_tuners = xc_core_num_ip_frontends;
                break;
             case PDT_DTTVFRONTEND:
            num_tuners = xc_num_dtt_frontends;
                break;
             case PDT_UNSPECIFIED:
             default: /*Lint fallthrough intentional*/
            num_tuners = 0;
                break;
        }
    return num_tuners;
}

/*******************************************************************************
 * CQ 01301110
 *  Function Name : XCGetNumberOfTuners
 *  Description   : This function gets the  number of active and total tuners for particular
 *                        frontend type
 *
 *  Parameters    :IN  prod_type
 *                        OUT *num_of_tuners -  number of tuners set by APISetNumberOfTuners. If not set
 *                                                   by the API, will return total number of tuners..
 *                        OUT *total_num_tuners - total number of tuners of frontend type.
 *
 ******************************************************************************/
void XCGetNumberOfTuners(PRODUCER_DEV_TYPE  prod_type, UBYTE *num_active_tuners, UBYTE *total_num_tuners )
{
    *num_active_tuners = 0;
    *total_num_tuners =0;

    switch(prod_type)
    {
        case PDT_SATFRONTEND:
            *num_active_tuners = ((xc_app_set_num_tuners & XC_FRONTEND_SATELLITE) ? xc_core_num_sat_frontends:xc_core_num_connected_sat_frontends);
            *total_num_tuners = xc_core_num_connected_sat_frontends;
        break;

        case PDT_CABLEFRONTEND:
            *num_active_tuners = ((xc_app_set_num_tuners & XC_FRONTEND_CABLE) ? xc_core_num_cable_frontends:xc_core_num_connected_cable_frontends);
            *total_num_tuners = xc_core_num_connected_cable_frontends;
        break;

        case PDT_DTTVFRONTEND:
            *num_active_tuners = ((xc_app_set_num_tuners & XC_FRONTEND_DTT) ? xc_core_num_dtt_frontends:xc_core_num_connected_dtt_frontends);
            *total_num_tuners = xc_core_num_connected_dtt_frontends;
        break;

        case PDT_IPFRONTEND:
            /*1476750*/
            *num_active_tuners = xc_core_num_ip_frontends;
            *total_num_tuners = xc_core_num_ip_frontends;
        break;

        case PDT_MEMORYFRONTEND:
            *num_active_tuners = xc_core_num_nwf_frontends;
            *total_num_tuners = xc_core_num_nwf_frontends;
        break;

        case PDT_UNSPECIFIED:
        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfCableFrontends
 *  Description   : Request number of cable frontends.
 *
 *  Parameters    : None
 *  Changes       : CQ855711.
 *  Returns       :
 *                  DEVICE_NO: number of satellite frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfCableFrontends(void)
{
    return(xc_core_num_cable_frontends);
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfIPFrontends
 *  Description   : Request number of ip frontends.
 *
 *  Parameters    : None
 *  Changes       : CQ855711.
 *  Returns       :
 *                  DEVICE_NO: number of ip frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfIPFrontends(void)
{
    return(xc_core_num_ip_frontends);
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfNwfFrontends
 *  Description   : Request number of memory frontends.
 *
 *  Parameters    : None
 *  Changes       : CQ855711.
 *  Returns       :
 *                  DEVICE_NO: number of memory frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfNwfFrontends(void)
{
    return(xc_core_num_nwf_frontends);
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfDTTFrontends
 *  Description   : Request number of digital terrestrial frontends.
 *
 *  Parameters    : None
 *  Changes       : CQ855711.
 *  Returns       :
 *                  DEVICE_NO: number of digital terrestrial frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfDTTFrontends(void)
{
    return(xc_core_num_dtt_frontends);
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfConnectedSatFrontends
 *  Description   : Returns the number of connected (internal and external)
 *                  satellite frontends.
 *
 *  Parameters    : None
 *  Changes       : none
 *  Returns       : DEVICE_NO: number of satellite frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfConnectedSatFrontends(void)
{
    return(xc_core_num_connected_sat_frontends);
}
/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfConnectedCableFrontends
 *  Description   : Returns the number of connected (internal and external)
 *                  cable frontends.
 *
 *  Parameters    : None
 *  Changes       : none
 *  Returns       : DEVICE_NO: number of cable frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfConnectedCableFrontends(void)
{
    return(xc_core_num_connected_cable_frontends);
}
/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfConnectedDTTFrontends
 *  Description   : Returns the number of connected (internal and external)
 *                  dtt frontends.
 *
 *  Parameters    : None
 *  Changes       : none
 *  Returns       : DEVICE_NO: number of dtt frontends.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfConnectedDTTFrontends(void)
{
    return(xc_core_num_connected_dtt_frontends);
}

/*******************************************************************************
 *
 *  Function Name : XCGetMaxNumberOfNullConsumers
 *  Description   : Request number of maximum number of null consumer xconnections.
 *
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       :
 *                  DEVICE_NO: maximum number of null consumer xconnections.
 *
 ******************************************************************************/
DEVICE_NO XCGetMaxNumberOfNullConsumerXConnections(void)
{
    return (XC_MAX_NUM_NULL_CONSUMERS);
}

#if defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(ENABLE_USB_FRONTEND_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfDemuxes
 *  Description   : Returns number of demuxes
 *
 *  Parameters    :
 *  Changes       : None.
 *  Returns       : Number of demuxes in system
 ******************************************************************************/

DEVICE_NO XCGetNumberOfDemuxes( void )
{
    return xc_num_demuxes;
}

#endif
/*** CQ855711 ***/
/*******************************************************************************
 *
 *  Function Name : XCSetCoreNumberofTuners
 *  Description   : This function is used to set number of tuners for particular
 *                       producer type.
 *
 * Parameters    :  prod_type     - Type of Producer.
 *                         num_of_tuners - Total number of tuner to be set.
 *
 * Changes       :
 * Returns       : OK - Success
 *                      NOT_OK - Failure
 ******************************************************************************/
STATUS XCSetCoreNumberofTuners(PRODUCER_DEV_TYPE prod_type, UBYTE num_of_tuners)
{
    STATUS ret_status = OK;
    SVM_PL_UPDATE_NUM_OF_TUNERS svm_pl_tuner_update ;

    switch(prod_type)
    {
        case PDT_SATFRONTEND:
        case PDT_CABLEFRONTEND:
        case PDT_DTTVFRONTEND:
        {
            /*CQ 01279925 */
            svm_pl_tuner_update.prod_type = prod_type;
            svm_pl_tuner_update.num_of_tuners = num_of_tuners;

            if (OSQEasyPost(&svm_pl_tuner_update,sizeof(SVM_PL_UPDATE_NUM_OF_TUNERS),SVM_EV_QUEUE, APP_TASK,
                       SVM_TASK, SVM_EV_UPDATE_NUM_OF_TUNERS) != OK)
            {
                 RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSetCoreNumberofTuners",
                 "Failed to set number of tuners "));
                 ret_status = NOT_OK;
            }
        }
        break;

        case PDT_MEMORYFRONTEND:
            xc_core_num_nwf_frontends = num_of_tuners;
        break;

         /* GET - IP  CQ1134276 */
        case PDT_IPFRONTEND:
            xc_core_num_ip_frontends = num_of_tuners;
        break;

        case PDT_FILE:
        case PDT_UNSPECIFIED:
        default:/*-lint fallthrough intentional*/
            ret_status = NOT_OK;
        break;
    }

    return(ret_status);
}

/*CQ 01279925*/
/*******************************************************************************
 *
 *  Function Name : ActionUpdateNumerOfTuners
 *  Description   : This function updates the number of tuners in Core set by the Application.
 *                        If the tuner count for a given type is reduced, then the function checks for
 *                        Null xconnections on each of the reduced tuners, destroys it and tries to
 *                        re-create it on an available tuner.
 *
 *  Changes      : Globals: xc_core_num_sat_frontends or xc_core_num_cable_frontends or
 *                                   xc_core_num_dtt_frontends
 *  Returns        : none
 ******************************************************************************/
STATUS ActionUpdateNumerOfTuners(void *payload)
{
    STATUS status = OK;
    CORE_CONNECTION *pcc = NULL;
    XCONNECTION xconn_list[MAX_XCONNECTIONS] = {0}; /*a tuner can be used in live,rec and tuning monitoring*/
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE xconn_loop_idx = 0;
    UBYTE num_xconn = 0;
    UBYTE core_num_tuners = 0;
    SVM_PL_UPDATE_NUM_OF_TUNERS *pld = (SVM_PL_UPDATE_NUM_OF_TUNERS *)payload;
    CORE_DEVICE_TYPE   core_dev_type    = DEVICE_TYPE_INVALID;
    ULONG sub_dev_type                  = INVALID_DEVICE_SUB_TYPE;
    UBYTE matching_fe                   = 0;
    UBYTE matching_fe_start_idx         = 0;
    UBYTE matching_fe_end_idx           = 0;
    USHORT rf_frontend_idx              = 0;

    switch (pld->prod_type)
    {
        case PDT_SATFRONTEND:
        {
            core_num_tuners = xc_core_num_sat_frontends;
            xc_core_num_sat_frontends = pld->num_of_tuners; /*Update the global with new value here itself because it will be
            used in taking action on the null consumer if present on reduced tuner (ref. XCCheckNullConsumer()).  */
            xc_app_set_num_tuners |= XC_FRONTEND_SATELLITE;
        }
        break;

        case PDT_CABLEFRONTEND:
        {
            core_num_tuners = xc_core_num_cable_frontends;
            xc_core_num_cable_frontends = pld->num_of_tuners; /*Update the global with new value here itself because it will be
            used in taking action on the null consumer if present on reduced tuner (ref. XCCheckNullConsumer()).  */
            xc_app_set_num_tuners |= XC_FRONTEND_CABLE;
        }
        break;

        case PDT_DTTVFRONTEND:
        {

            core_num_tuners = xc_core_num_dtt_frontends;
            xc_core_num_dtt_frontends = pld->num_of_tuners; /*Update the global with new value here itself because it will be
            used in taking action on the null consumer if present on reduced tuner (ref. XCCheckNullConsumer()).  */
            xc_app_set_num_tuners |= XC_FRONTEND_DTT;
        }
        break;

        default:
        break;

    }

    /*CQ01279925*/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "Setting tuners core_num_tuners=%d, num_of_tuners=%d",
                        core_num_tuners,pld->num_of_tuners));

    if (core_num_tuners != pld->num_of_tuners)
    {
        RESGetDeviceTypeAndSubType(pld->prod_type, &core_dev_type, &sub_dev_type);
        matching_fe_start_idx = ((core_num_tuners < pld->num_of_tuners) ? core_num_tuners : pld->num_of_tuners);
        matching_fe_end_idx = ((core_num_tuners > pld->num_of_tuners) ? core_num_tuners : pld->num_of_tuners);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "matching_fe_start_idx=%d, matching_fe_end_idx=%d",
                            matching_fe_start_idx,matching_fe_end_idx));

        for(; (rf_frontend_idx < CORE_MAX_NUM_RF_FE) &&(matching_fe < matching_fe_end_idx); rf_frontend_idx++)
        {
            if((xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_type == core_dev_type) &&
            (xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_sub_type == sub_dev_type))
            {
                matching_fe++;

                if(matching_fe > matching_fe_start_idx)
                {
                    if (core_num_tuners > pld->num_of_tuners)
                    {
                        /* there is reduction in number of tuners so check if there is a null consumer xconn on
                                            any of the reduced tuner ids. If so, destroy it and try to create it on another available tuner.*/
                        (void) XCGetFrontendXconnList(pld->prod_type,xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_no,&num_xconn,xconn_list);

                        for (xconn_loop_idx = 0; xconn_loop_idx < num_xconn ; xconn_loop_idx++)
                        {
                            xconnection = xconn_list[xconn_loop_idx];
                            if (XCGetCoreConnection(xconnection, &pcc) == OK)
                            {
                                if (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
                                {
                                    status = XCHandleNullConsumerOnDisabledTuner(pcc, TRUE);
                                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "NULL Xconnection destroyed on disabled tuner !!!"));
                                    if (status != OK)
                                    {
                                        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "Error handling Null on Tuner %d, Type=%d, status=%d",
                                                                xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_no,pld->prod_type,status));
                                    }
                                }
                            }
                        }
                        xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_state = DEVICE_NOT_IN_USE;
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "Setting tuner %d to DEVICE_NOT_IN_USE rf_frontend_idx %d",
                                            matching_fe,rf_frontend_idx));
                    }
                    else
                    {
                        /* there is an increase in number of tuners.set the device state to unallocated */
                        xc_rf_frontends[rf_frontend_idx].prod.prod_device.dev_state = DEVICE_UNALLOCATED;
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionUpdateNumerOfTuners", "Setting tuner %d to DEVICE_UNALLOCATED rf_frontend_idx %d",
                                            matching_fe,rf_frontend_idx));
                    }
                }
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfPlayFiles
 *  Description   : Request number of play files.
 *
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       :
 *                  DEVICE_NO: number of play files.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfPlayFiles(void)
{
    return(XC_MAX_NUM_PLAY_FILES);
}


/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfDecoders
 *  Description   : Request number of decoders.
 *
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       :
 *                  DEVICE_NO: number of decoders.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfDecoders(void)
{
    return(xc_num_decoders);
}


/*******************************************************************************
 *
 *  Function Name : XCGetNumberOfRecordFiles
 *  Description   : Request number of record files.
 *
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       :
 *                  DEVICE_NO: number of record files.
 *
 ******************************************************************************/
DEVICE_NO XCGetNumberOfRecordFiles(void)
{
    return(XC_MAX_NUM_RECORD_FILES);
}


/*******************************************************************************
 *
 *  Function Name : XCEndDemux
 *  Description   : Function to free a demultiplexer. Producers and consumers
 *                  have private methods to do this but in the case of a demux this is not
 *                  necessary because there are not several types of demux.
 *
 *  Parameters    :
 *                  XC_DEMUX *: Pointer to the demux to be freed.
 *  Changes       : None.
 *  Returns       :
 *                  OK: always.
 *
 ******************************************************************************/
STATUS XCEndDemux (XC_DEMUX *pdemux, UBYTE xconn_index)
{
    CONTEXT    *context;
    STATUS    status;
    UBYTE   loop_idx = 0;
    CORE_CONNECTION *pcc = pdemux->pcc[xconn_index];

    status = CONTEXT_GetContextByXconnection(pcc->xconnection, &context);

    if ((status == OK)&&(context->component_context.b_start_subtitle == TRUE))
    {
        SubtFilterEnd();
        LsdDecoderEnd();
    }

    if((pdemux->pcr_recovery_enabled == TRUE) &&
       ((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)||
       (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE) ||
       (pcc->conn_id == GetXconnIdForAbrVod())))
    {  /* ULive01170731-OTT VOD development in CORE */
        HDIDisablePcrRecoveryXt(pdemux->demux_device.dev_no);
        XCGetLock();
        pdemux->pcr_pid = INVALID_PCR_PID;
        pdemux->pcr_recovery_enabled = FALSE;
        XCFreeLock();
    }

    /* Notify the drivers that this demux can be unrouted */
    /* CR 1273069 - IP PVR - Demux Sharing support */
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCEndDemux",
                      "Calling DemuxUnroute demux_no[%d] xconn[%d]",
                      pdemux->demux_device.dev_no, pcc->xconnection));
    (void) DemuxUnroute (pdemux->demux_device.dev_no, pcc->xconnection);

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 6", "DemuxUnroute done for Xconnection %u", pcc->xconnection));

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 7", "DemuxUnroute done for Xconnection %u", pcc->xconnection));

    XCGetLock();

    pdemux->pcc[xconn_index] = NULL;    /* clear CORE_CONNECTION pointer */

    /* Set resource as UNALLOCATED only if it is not asigned to any xconnection */
    for (loop_idx = 0; loop_idx < MAX_XCONN_SHARING_DEMUX; loop_idx++)
    {
        if (pdemux->pcc[loop_idx] != NULL) break;
    }
    if (loop_idx == MAX_XCONN_SHARING_DEMUX)
    {
        pdemux->demux_device.dev_state = DEVICE_UNALLOCATED;
    }
    XCFreeLock();

    return OK;
}

#ifdef ENABLE_ABR_CLEAR
STATUS GetAbrVodPlayPosition(CORE_CONNECTION *pcc, LONG *playback_position)
{
    XCONN_EXT_INFO xconn_ext_info;
    STATUS status = NOT_OK;

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));

    /*For Abr VOD xocnn type would be network file playback*/
    if((pcc != NULL) && (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
    {
        status = X48_GetXconnExtendedInfo(pcc->xconnection, ABR_VOD_CONFIG_INFO, &xconn_ext_info);
        if(status == OK)
        {
            *playback_position = xconn_ext_info.INFO.abrvod_param.initial_playback_position;
        }
    }

    return status;
}
#endif

#ifdef ENABLE_NWFILE_PLAYBACK
/*******************************************************************************
 *
 *  Function Name : SetAbrVodPlayPosition
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                  OK: NOT_OK
 *
 ******************************************************************************/
static STATUS SetAbrVodPlayPosition(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    LONG playback_position = 0;

#ifdef ENABLE_DRM_ABR
    status = VGSS_GetAbrVodPlayPosition(pcc, &playback_position);
    if(status == OK)
    {
        status = AbrNwPlbSetPosition(pcc->xconnection, playback_position);
    }
#endif
#ifdef ENABLE_ABR_CLEAR/* Clear Content */
    status = GetAbrVodPlayPosition(pcc, &playback_position);
    if(status == OK)
    {
        status = AbrNwPlbSetPosition(pcc->xconnection, playback_position);
    }
#endif /*ABR_TEST_CODE*/

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAbrVodPlayPosition", "status=%d", status));
    playback_position = playback_position; /*To supress lint warnings*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetAbrLivePlayPosition
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                  OK: NOT_OK
 *
 ******************************************************************************/
static STATUS SetAbrLivePlayPosition(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    SVM_PL_NW_PB_SET_POSITION position = {0};
    XCONN_EXT_INFO xconn_ext_info;

    memset(&xconn_ext_info, 0,sizeof(XCONN_EXT_INFO));

    if (XSTATUS_OK == X48_GetXconnExtendedInfo(pcc->xconnection, ABR_LIVE_INFO, &xconn_ext_info))
    {
        position.position_in_milliseconds = (LONG)xconn_ext_info.INFO.abr_live_param.offset_in_ms;
        position.xconnection = pcc->xconnection;
        position.offset = xconn_ext_info.INFO.abr_live_param.offset_type;
        position.request_tag = 0;
        status = ActionSVMNWPBSetPosition(&position);
    }
    return status;
}
#endif /*ENABLE_NWFILE_PLAYBACK*/

#if (defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM))

/*******************************************************************************
 *
 *  Function Name : SetStartPosition
 *  Description   : Sets the playback and transcode  positions.
                    Set position is done for xconn type XCONNTYPE_PLAYBACK and XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE.
                    Here absolute position is set for both xconn type.In case of RB playback after virtual boundary
                    set, it becomes relative position.
 *  Parameters    : pcc - Core Connection
 *  Changes       : None.
 *  Returns       :
 *                  OK- Success
 *                  NOT_OK -Failure
 ******************************************************************************/

static STATUS SetStartPosition(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    XCONN_EXT_INFO virtual_xconn_ext_info = {0};
    XCONN_EXT_INFO xconn_ext_info = {0};
    XLONG position = XDURATION_MAX;
    XBOOL is_resume = XFALSE;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    XPOSITION_OFFSET offset = XPOSITION_OFFSET_START;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SetStartPosition", "conn_type = %d",
                  pcc->conn_type));

    /*Return for all xcon type other than XCONNTYPE_PLAYBACK and XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE */
    if(pcc->conn_type != XCONNTYPE_PLAYBACK && pcc->conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SetStartPosition", "conn_type = %d doesn't need set position return OK",
                  pcc->conn_type));
        return OK;
    }

    /*After virtual boundary set, position will be relative otherwise position will be absolute */

    if(X48_GetXconnExtendedInfo(pcc->xconnection,
                    PB_FILE_VIRTUAL_BOUNDARY_INFO,
                    &virtual_xconn_ext_info) == XSTATUS_OK)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SetStartPosition", "Virtual boundary info Start position = %d End position = %d",
                  virtual_xconn_ext_info.INFO.boundary_info.start_position_in_ms,virtual_xconn_ext_info.INFO.boundary_info.end_position_in_ms));
    }

    if(pcc->conn_type == XCONNTYPE_PLAYBACK)
    {
        if (X48_GetXconnExtendedInfo(pcc->xconnection,
                                 PLAYBACK_EXT_INFO,
                                 &xconn_ext_info) == XSTATUS_OK)
        {
            status = OK;
            if(xconn_ext_info.INFO.playback.is_resume == XTRUE )
            {
               position = xconn_ext_info.INFO.playback.position + virtual_xconn_ext_info.INFO.boundary_info.start_position_in_ms;
            }
            else
            {
                position = virtual_xconn_ext_info.INFO.boundary_info.start_position_in_ms;
            }
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SetStartPosition", "position = %lu",
                  position));
            /* For RB playback, offset would be EOF.(Bug:CSCvn01372)*/
            if(xconn_ext_info.INFO.playback.playback_content_type == CONTENT_TYPE_RB)
            {
                offset = XPOSITION_OFFSET_END;
            }
        }
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
    {

        xconn_ext_info.INFO.transcode.trans_info_mask = (TRANSCODE_INFO_TYPE_IS_RESUME |
                                                         TRANSCODE_INFO_TYPE_RESUME_POSITION);
        if (X48_GetXconnExtendedInfo(pcc->xconnection,
                                 TRANSCODE_EXT_INFO,
                                 &xconn_ext_info) == XSTATUS_OK)
        {
            status = OK;
            if(xconn_ext_info.INFO.transcode.is_resume == XTRUE )
            {
               position = xconn_ext_info.INFO.transcode.position + virtual_xconn_ext_info.INFO.boundary_info.start_position_in_ms;
            }
            else
            {
               position = virtual_xconn_ext_info.INFO.boundary_info.start_position_in_ms;
            }
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SetStartPosition", "position = %lu",
                  position));
        }
    }
#endif
    if(position != XDURATION_MAX && status == OK)
    {
           status = PLBFileSetPosition(pcc->xconnection,position,offset);
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SetStartPosition",
                      "status=%d", status));
    return status;
}

#else

#ifdef  ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : SetTranscodeResumePosition
 *  Description   : Sets the Transcoding resume position by checking if its a Resume
 *                  scenario
 *  Parameters    : pcc - Core Connection
 *  Changes       : None.
 *  Returns       :
 *                  OK- Success
 *                  NOT_OK -Failure
 ******************************************************************************/
static STATUS SetTranscodeResumePosition(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    XCONN_EXT_INFO xconn_ext_info = {0};

    xconn_ext_info.INFO.transcode.trans_info_mask = (TRANSCODE_INFO_TYPE_IS_RESUME |
                                                     TRANSCODE_INFO_TYPE_RESUME_POSITION);
    if (X48_GetXconnExtendedInfo(pcc->xconnection,
                                 TRANSCODE_EXT_INFO,
                                 &xconn_ext_info) == XSTATUS_OK)
    {
        status = OK;

        if (xconn_ext_info.INFO.transcode.is_resume == XTRUE)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "SetTranscodeResumePosition", "position = %lu",
                              xconn_ext_info.INFO.transcode.position));

            status = PLBFileSetPosition(pcc->xconnection,
                                        xconn_ext_info.INFO.transcode.position,XPOSITION_OFFSET_START);
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SetTranscodeResumePosition",
                      "status=%d", status));
    return status;
}
#endif /* ENABLE_SYNC_AND_GO */
#endif /*(defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM))*/

/*******************************************************************************
 * Function Name : ConvertDeviceTypeToSpecficConsType
 * Description   : Converts core device type to CDT
 *
 *
 * Parameters    :CORE_DEVICE_CLASS *dev_class[IN]
 *                CONSUMER_DEV_TYPE *cons_dev_type[OUT]
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void ConvertDeviceTypeToSpecficConsType(CORE_DEVICE_CLASS *dev_class, CONSUMER_DEV_TYPE *cons_dev_type)
{
    switch(dev_class->dev_type)
    {
        case DEVICE_TYPE_FILE:
            *cons_dev_type = CDT_FILE;
        break;

        case DEVICE_TYPE_DECODER:
            *cons_dev_type = CDT_DECODER;
        break;

        case DEVICE_TYPE_DUMMY_CONSUMER:
        case DEVICE_TYPE_NULL_CONSUMER:
            *cons_dev_type = CDT_UNSPECIFIED;
        break;

/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD converting device type to consumer type */
        case DEVICE_TYPE_PESFILTER_CONSUMER:
            *cons_dev_type = CDT_PES_FILTER;
        break;
/* END_IRIS_DATA */

#ifdef ENABLE_MEDIA_GATEWAY
        case DEVICE_TYPE_NETWORK_CONSUMER:
            *cons_dev_type = CDT_DRM_TO_NETWORK;
        break;
#endif /* ENABLE_MEDIA_GATEWAY */
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        case DEVICE_TYPE_TRANSCODER:
        if (dev_class->dev_sub_type == (ULONG)DEVICE_TRANSCODER_DRM_TO_NETWORK)
        {
            *cons_dev_type = CDT_DECODER_TO_DRM_TO_NETWORK;
        }
        else if (dev_class->dev_sub_type == (ULONG)DEVICE_TRANSCODER_DRM_TO_STORAGE)
        {
            *cons_dev_type = CDT_DECODER_TO_DRM_TO_FILE;
        }
        else
        {
            *cons_dev_type = CDT_UNSPECIFIED;
        }
        break;
#endif
        default:
            *cons_dev_type = CDT_UNSPECIFIED;
        break;

    }
}
/*******************************************************************************
 * Function Name : ConvertDeviceStateToResAvailability
 * Description   : Converts core device state to RES_AVAILABILITY
 *
 *
 * Parameters    :CORE_DEVICE_STATE core_device_state[IN]
 *                RES_AVAILABILITY *res_avail[OUT]
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void ConvertDeviceStateToResAvailability(CORE_DEVICE_STATE core_device_state, RES_AVAILABILITY *res_avail)
{
    switch(core_device_state)
    {
        case DEVICE_UNALLOCATED:
            *res_avail = RES_UNALLOCATED;
        break;

        case DEVICE_CONFIGURED:
            *res_avail = RES_CONFIGURED;
        break;

        case DEVICE_ALLOCATED:
            *res_avail = RES_ALLOCATED;
        break;

        default:
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCInitDemux
 *  Description   : Function to initialise a demultiplexer. Producers and consumers
 *                  have private methods to do this but in the case of a demux, this is not
 *                  necessary because there are not several types of demux. If there are any
 *                  problems with the initialisation, notification is sent to PSC.
 *
 *  Parameters    :
 *                  CORE_CONNECTION *: Pointer to the xconn with the demux to be initialised.
 *  Changes       : None.
 *  Returns       :
 *                  OK: always.
 *
 ******************************************************************************/
STATUS XCInitDemux(XC_DEMUX *pdemux, UBYTE xconn_index)
{
    STATUS status;
    DEVICE_NO cons_device = pdemux->pcc[xconn_index]->pcons->cons_device.dev_no;
    XCONN_CONNECT_RESULT xconn_error = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
    CONSUMER_DEV_TYPE cons_type = CDT_UNSPECIFIED;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    CORE_CONNECTION *pcc = pdemux->pcc[xconn_index];
    CONTEXT    *context;
#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
    SHIM_IP_PARAM param_dev_config = {{0}}, param_nw_config = {{0}};
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
#endif

    /* init PCR fields */

    /* Drivers should ignore cons_device if the consumer is a FILE.
    Core is passing zero in that case. */
    if ((pcc->pcons->cons_device.dev_type == DEVICE_TYPE_FILE) ||
        (pcc->pcons->cons_device.dev_type == DEVICE_TYPE_NETWORK_CONSUMER))
    {
        cons_device = 0;
    }

#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
    if(XCONNTYPE_VOD_PLAYBACK == pcc->conn_type)
    {
        PLAYER_FindSessionByXConnection(pcc->xconnection, &player_object, &session_object);

        param_dev_config.device_config.protocol_type = SHIM_IPFE_IP_PRO_INET;
        param_dev_config.device_config.mode    = SHIM_IPFE_BUFFERED_MODE;
        HDISHIM_SetIPParams(pcc->xconnection, SHIM_PARAM_IPFE_DEVICE_CONFIG, &param_dev_config);

        param_nw_config.net_config.filter_type = SHIM_IP_FILTER_DEST_ONLY;

        PLAYER_GetParameter(player_object, session_object, PLAYER_PRIV_PARAM_TYPE_DEST_IP,
                            param_nw_config.net_config.dest_ip_address);

        PLAYER_GetParameter(player_object, session_object, PLAYER_PRIV_PARAM_TYPE_DEST_PORT,
                            &(param_nw_config.net_config.dest_port_num));

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCInitDemux", "Dest IP - %s & PORT is %d",
                        param_nw_config.net_config.dest_ip_address, param_nw_config.net_config.dest_port_num));

        HDISHIM_SetIPParams(pcc->xconnection, SHIM_PARAM_IPFE_NETWORK_CONFIG, &param_nw_config);
    }
#endif

/*ULive01750465-[OTT DRM] - VOD playback will not resume when tuned back from Live Service.*/
#ifdef ENABLE_NWFILE_PLAYBACK
    if(pcc->conn_id == GetXconnIdForAbrVod())
    {
        (void)SetAbrVodPlayPosition(pcc);
    }
    /*ULive01942620 -Restrart Event support in MW */
    else if (pcc->conn_id == E_XCONNID_OTT_ABR1_LIVE1)
    {
        (void)SetAbrLivePlayPosition(pcc);
    }
    else if (pcc->conn_id == E_XCONNID_VOD_PLAY1)
    {
        (void)SetNonTsVodPlayPosition(pcc);
    }
#endif /* ENABLE_NWFILE_PLAYBACK */

/*When we do resume playback (live pause or resume) or resume transcoding, before xpvr sets the play position,
mediastreamer, while initializing MDI, internally sets the play position to zero (happening MS_PrepareItem Level 1).
So we are getting MDI callback notifying the assignments corresponding to zeroth position,examples
1) parental rating of 0th position(higher parental rating) triggers the parental pop up even though the current
playing position parental value is less.
2) if pmt update comes in transcode to disk we kill the xconn and start the new xconn with resume position in that case
also pmt of 0th position will come first and the pmt of set position will come, which is again a pmt update which will
try to kill the current connection and start the new xonnection and goes in loop.

to solve this in core we set the position before MS_Prepare level 1 for all(Playback and Transcode to disk) usecases*/

#if (defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM))
    (void)SetStartPosition(pcc);
#else
#ifdef ENABLE_SYNC_AND_GO
    if(pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
    {
        (void)SetTranscodeResumePosition(pcc);
    }
#endif /* ENABLE_SYNC_AND_GO */
#endif

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_type);
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE,
                        INS_FILE_LINE,
                        "XCInitDemux",
                        "Calling DemuxRoute demux_no[%d] xconn[%d] fe_type[%d] "
                        "fe_dev_no[%d] cons_type[%x] cons_device[%x]\n",
                        pdemux->demux_device.dev_no,
                        pcc->xconnection,
                        pcc->pprod->selected_fe,
                        pcc->pprod->prod_device.dev_no,
                        cons_type, cons_device));

           /* CR 1273069 - IP PVR - Demux Sharing support */
    status = DemuxRoute (pdemux->demux_device.dev_no, pcc->xconnection,
                                        pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no,
                                        cons_type, cons_device);
    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 12", "DemuxRoute called for Xconnection %u, status is %u",
                        pcc->xconnection, status));

    if (status != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCInitDemux", "DemuxRoute(xconn %u demux %u, prod <%u, %u>, cons <%u, %u>) Failed with %u",
                        pcc->xconnection,
                        pdemux->demux_device.dev_no,
                        pcc->pprod->selected_fe,
                        pcc->pprod->prod_device.dev_no,
                        cons_type,
                        cons_device,
                        status));

#ifdef ENABLE_NWFILE_PLAYBACK
        XCGetLock();
        pdemux->demux_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
#endif /* ENABLE_NWFILE_PLAYBACK */

        if (pcc->notify_client)
        {

            XCFileConvertHDIErrorToXconnError(status,&xconn_error);


            /* Notify error to PSC */
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                                              xconn_error);
                }
            }
#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                                          xconn_error);
            }
#endif

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCInitDemux", "Notify (conn) error route demux %d", pcc->xconnection));
        }
    }
    else
    {
        STATUS xconn_status = NOT_OK;

        XCGetLock();
        pdemux->demux_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();

        xconn_status = CONTEXT_GetContextByXconnection(pcc->xconnection, &context);

        if((xconn_status == OK)&&(context->component_context.b_start_subtitle == TRUE))
        {
            SubtFilterInit (pdemux->demux_device.dev_no,  pdemux->num_data_filters);
            LsdDecoderInit (pdemux->demux_device.dev_no,  pdemux->num_data_filters);
        }

#if (defined(IP_VOD_PLAYER_USED) && !defined(CDI))
        /* Post a message to the PFM here to start sending data to demux */
        if(XCONNTYPE_VOD_PLAYBACK == pcc->conn_type)
        {
            OSQEasyPost(&(pcc->xconnection), sizeof(pcc->xconnection), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_XCONN_RESOURCES_ALLOCATED);
        }
#endif
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCLoadXLocatorInProducer
 *  Description   : Load XLOCATOR info in producer
 *
 *  Parameters    :
 *                  XC_PRODUCER*: producer to be updated with XLOCATOR info.
 *                  XLOCATOR*: info to be loaded.
 *  Changes       : None.
 *  Returns       : void
 *
 ******************************************************************************/
void XCLoadXLocatorInProducer(XC_PRODUCER *pprod, const XLOCATOR *src_cfg, XCONNID conn_id)
{
    USHORT temp;
    XC_FRONTEND_PRODUCER *pfp;
    XC_IPFE_PRODUCER *pipfp = NULL;
#ifdef ENABLE_NWFILE_PLAYBACK
    XC_NWFILE_PRODUCER *pnwfp = NULL;
#endif /* ENABLE_NWFILE_PLAYBACK */

    switch (src_cfg->type.event.tag & 0xF0)
    {
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        case XLOCATOR_TYPE_IP_PROGRAM:
#else
        case XLOCATOR_TYPE_IP_VOD:
#endif
        {
#ifdef ENABLE_NWFILE_PLAYBACK
            if( src_cfg->type.event.tag == XLOCATOR_TYPE_IP_PROGRAM_URI )
            {
                XCGetLock();

                pnwfp = (XC_NWFILE_PRODUCER *) pprod;

                pnwfp->current_service.transport_stream_id = IP_VOD_DEFAULT_TRANSPORT_STREAM_ID;

                pnwfp->current_service.original_network_id = IP_VOD_DEFAULT_NETWORK_ID;

                XCFreeLock();

                /* We set these dummy values in nwf database, for ABR VOD */
                /* ULive01170731-OTT VOD development in CORE */
               SetNetworkFileProducerURI((XC_NWFILE_PRODUCER *)pprod, src_cfg, conn_id);

            }
            else
#endif /* ENABLE_NWFILE_PLAYBACK */
            {
                pipfp = (XC_IPFE_PRODUCER *) pprod;

                XCGetLock();

                temp = (USHORT)(src_cfg->type.event.transport_stream_id[0]);
                pipfp->current_service.transport_stream_id =
                   (USHORT)((temp<<8) | (src_cfg->type.event.transport_stream_id[1]));

                temp = (USHORT)(src_cfg->type.event.original_network_id[0]);
                pipfp->current_service.original_network_id =
                   (USHORT)((temp<<8) | (src_cfg->type.event.original_network_id[1]));

                XCFreeLock();
            }
        }
            break;

        case XLOCATOR_TYPE_EVENT_DVB_SI:    /* that will pick all event tags */
        {
            pfp = (XC_FRONTEND_PRODUCER *) pprod;

            XCGetLock();

            temp = (USHORT)(src_cfg->type.event.transport_stream_id[0]);
            pfp->current_service.transport_stream_id =
               (USHORT)((temp<<8) | (src_cfg->type.event.transport_stream_id[1]));

            temp = (USHORT)(src_cfg->type.event.original_network_id[0]);
            pfp->current_service.original_network_id =
               (USHORT)((temp<<8) | (src_cfg->type.event.original_network_id[1]));

            XCFreeLock();
          }
            break;

        case XLOCATOR_TYPE_FILE:    /* that will pick all file tags */

            XCGetLock();
            memcpy(((XC_FILE_PRODUCER*)pprod)->file_name,
               src_cfg->type.file.file_name, MAX_EVENT_FILE_NAME);
            XCFreeLock();
               break;

        default: /* Not possible, it was checked before */
            break;
       }
}

/*******************************************************************************
 *
 *  Function Name : XCLoadXLocatorInCoreConn
 *  Description   : Load service_id and event_id from XLOCATOR info in producer
 *
 *  Parameters    :
 *                  CORE_CONNECTION*: CORE_CONNECTION to be updated with XLOCATOR info.
 *                  XLOCATOR*: info to be loaded.
 *  Changes       : None.
 *  Returns       : void
 *
 ******************************************************************************/
void XCLoadXLocatorInCoreConn(CORE_CONNECTION *pcc, const XLOCATOR *src_cfg)
{
    USHORT temp;

    switch (src_cfg->type.event.tag & 0xF0)
    {
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        case XLOCATOR_TYPE_IP_PROGRAM:
#else
        case XLOCATOR_TYPE_IP_VOD:
#endif
        {
#ifdef ENABLE_NWFILE_PLAYBACK
            if( src_cfg->type.event.tag == XLOCATOR_TYPE_IP_PROGRAM_URI )
            {
                XCGetLock();
                pcc->tuned_service_id = IP_VOD_DEFAULT_SERVICE_ID;
                XCONN_LEVEL3_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XCLoadXLocatorInCoreConn",
                                  "xconn %u: pcc->tuned_service_id set to default %u",
                                  pcc->xconnection, pcc->tuned_service_id));
                XCFreeLock();
            }
            else
#endif /* ENABLE_NWFILE_PLAYBACK */
            {
                XCGetLock();

                temp = (USHORT)(src_cfg->type.event.event_id[0]);
                pcc->program_event_id =
                   (USHORT)((temp<<8) | (src_cfg->type.event.event_id[1]));

                temp = (USHORT)(src_cfg->type.event.service_id[0]);
                pcc->tuned_service_id =
                   (USHORT)((temp<<8) | (src_cfg->type.event.service_id[1]));

                XCONN_LEVEL3_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XCLoadXLocatorInCoreConn",
                                  "xconn %u: pcc->tuned_service_id %u, pcc->program_event_id %u ",
                                  pcc->xconnection, pcc->tuned_service_id, pcc->program_event_id));

                XCFreeLock();
            }
        }
            break;

        case XLOCATOR_TYPE_EVENT_DVB_SI:    /* that will pick all event tags */
        {
            XCGetLock();

            temp = (USHORT)(src_cfg->type.event.event_id[0]);
            pcc->program_event_id =
               (USHORT)((temp<<8) | (src_cfg->type.event.event_id[1]));

            temp = (USHORT)(src_cfg->type.event.service_id[0]);
            pcc->tuned_service_id =
               (USHORT)((temp<<8) | (src_cfg->type.event.service_id[1]));

            XCONN_LEVEL3_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XCLoadXLocatorInCoreConn",
                             "xconn %u: pcc->tuned_service_id %u, pcc->program_event_id %u ",
                             pcc->xconnection, pcc->tuned_service_id, pcc->program_event_id));

            XCFreeLock();
        }
            break;

        default: /* Not possible, it was checked before */
            break;
    }
}

#ifdef ENABLE_NWFILE_PLAYBACK
/****************************************************************************
*
*  Function Name : SetAbrVodUri
*  Description   : Sets abr vod delivery parameters in nwf database,
*                  the same database will be reffered in retrieving the parameters
*                  back,
*  Parameters    : [In] XC_NWFILE_PRODUCER *pnwfp,
*                  [In] const XLOCATOR *src_cfg
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void SetNetworkFileProducerURI(XC_NWFILE_PRODUCER *pnwfp, const XLOCATOR *src_cfg, XCONNID conn_id)
{
    if((conn_id == GetXconnIdForAbrVod())
        || (conn_id == GetXconnIdForStreamFromVerticalDevice()))
    {
        strcpy((char*)pnwfp->nwf_src_details.uri,
               (const char *)src_cfg->type.ip_program.data.uri);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNetworkFileProducerURI", "uri %s", pnwfp->nwf_src_details.uri));
    }
}

#endif /* ENABLE_NWFILE_PLAYBACK */

/*******************************************************************************
 *
 *  Function Name : XCLoadXLocatorInConsumer
 *  Description   : Load XLOCATOR info in consumer
 *
 *  Parameters    :
 *                  XC_CONSUMER*: consumer to be updated with XLOCATOR info.
 *                  XLOCATOR*: info to be loaded.
 *  Changes       : None.
 *  Returns       : void
 *
 ******************************************************************************/
void XCLoadXLocatorInConsumer(XC_CONSUMER *pcons, const XLOCATOR *dest_cfg)
{
    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:     /* that will pick all file tags */
            XCGetLock();
           (void)memcpy(((XC_FILE_CONSUMER*)pcons)->file_name, dest_cfg->type.file.file_name, MAX_EVENT_FILE_NAME);
            XCFreeLock();
            break;

        case XLOCATOR_TYPE_DECODER:
            /* In this case, although the XLOCATOR is carrying decoder_id, we
            don't have anything to do because this parameter was already used to
            allocate the decoder. Decoders are not managed dynamically like
            front-end and file resources. */
            break;

        case XLOCATOR_TYPE_UNSPECIFIED:
            /* Null consumer, nothing to do */
            break;

        default:
            break;
    }
}

void XCGetServiceRefFromXLocator(const XLOCATOR *src_cfg, SERVICE_REF *new_service_ref)
{
    SERVICE_REF tmp_srv_ref;
    XUSHORT temp;


    temp = (XUSHORT)(src_cfg->type.event.original_network_id[0]);        /* nasty... */
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.original_network_id[1]));
    tmp_srv_ref.original_network_id = temp;

    temp = (XUSHORT)(src_cfg->type.event.transport_stream_id[0]);
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.transport_stream_id[1]));
    tmp_srv_ref.transport_stream_id = temp;

    temp = (XUSHORT)(src_cfg->type.event.service_id[0]);
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.service_id[1]));
    tmp_srv_ref.service_id = temp;

    memcpy(new_service_ref,&tmp_srv_ref,sizeof(SERVICE_REF));

}

/*******************************************************************************
 *
 *  Function Name : XCGetDeviceTypeFromXLocator
 *  Description   : Return the device type of producing XLocator
 *
 *  Parameters    : xlocator of the producer
 *  Changes       : device_type - fills in device type here
 *  Returns       : NOT_OK if unable to determine device type - otherwise OK
 *     NOTE : If it is unable to determine the device type - it returns the device type of the NULL_CONSUMER
 *
 ******************************************************************************/
STATUS XCGetDeviceTypeFromXLocator(const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE *device_type)
{
    SERVICE_REF tmp_srv_ref;
    DELIVERY_DESC tmp_delivery = {0}; /* Modified along with CQ896530 Fix */
    XUSHORT temp;
    STATUS status;
    IP_DELIVERY_DESC_EX this_delivery_params;
#ifndef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    UBYTE null_cons_desc_tag = GetNULLConsumerDescriptorTag();
#else
    UBYTE null_cons_desc_tag = GetDeliveryDescTagFromProdType((ULONG)ConvertAPIFETypeToCoreFEType(GetFrontEndForHybridService()));
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetDeviceTypeFromXLocator", "null_cons_desc_tag[%d]", null_cons_desc_tag));

    if( src_cfg->type.event.tag == XLOCATOR_TYPE_IP_PROGRAM_URI )
    {
        *device_type = PDT_MEMORYFRONTEND;
         return OK;
    }
    if((src_cfg->type.event.tag & 0xF0) == XLOCATOR_TYPE_FILE)
    {
         *device_type = PDT_FILE;
         return OK;
    }

    temp = (XUSHORT)(src_cfg->type.event.original_network_id[0]);        /* nasty... */
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.original_network_id[1]));
    tmp_srv_ref.original_network_id = temp;

    temp = (XUSHORT)(src_cfg->type.event.transport_stream_id[0]);
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.transport_stream_id[1]));
    tmp_srv_ref.transport_stream_id = temp;

    temp = (XUSHORT)(src_cfg->type.event.service_id[0]);
    temp = (XUSHORT)((temp<<8) | (src_cfg->type.event.service_id[1]));
    tmp_srv_ref.service_id = temp;

    do{
        status = GetIPServiceDescriptor(&tmp_srv_ref, &tmp_delivery);
        if(status == OK)
        {
            *device_type = PDT_IPFRONTEND;
            return OK;
        }

        if( OK == (status = GetNwfDeliveryParams(&tmp_srv_ref,&this_delivery_params)) )
        {
            switch(this_delivery_params.del_type)
            {
                case HTTP_TS_PLAYBACK:
                    tmp_delivery.tag = (UBYTE)DT_IP_NTW_TS_STREAMING;
                    break;

                case HTTP_NONTS_PLAYBACK:
                case HTTP_NONTS_PLAYBACK_SECURE:
                    tmp_delivery.tag = (UBYTE)DT_IP_NTW_NON_TS_STREAMING;
                    break;

                case HTTP_ABR_PLAYBACK:
                    tmp_delivery.tag = (UBYTE)DT_IP_ABR_DELIVERY_SYSTEM;
                    break;

                case IP_UDP_PLAYBACK:
                    tmp_delivery.tag = (UBYTE)DT_IP_NTW_UDP_PLAYBACK;
                    break;

                case IP_MULTICAST_PLAYBACK:
                    tmp_delivery.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
                    break;

                case CABLE_PLAYBACK:
                    tmp_delivery.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
                    break;

                default:
                    break;

            }
            break;
        }

#ifdef MULTIPLE_DELIVERY_SYSTEM_SUPPORT

        tmp_delivery.tag = null_cons_desc_tag;
        status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);

        if(OK == status)
        {
            break;
        }

        if((null_cons_desc_tag !=(UBYTE)DT_SAT_DELIVERY_SYSTEM) &&
           (XCGetNumberOfSatFrontends() > 0))
        {
            tmp_delivery.tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
        }

        if(OK == status)
        {
            break;
        }

        if((null_cons_desc_tag !=(UBYTE)DT_IP_DELIVERY_SYSTEM) &&
           ((XCGetNumberOfNwfFrontends() > 0) || ( XCGetNumberOfIPFrontends() > 0 )))
        {
            tmp_delivery.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
        }

        if(OK == status)
        {
            break;
        }

        if((null_cons_desc_tag != (UBYTE)DT_CABLE_DELIVERY_SYSTEM)&&
           (XCGetNumberOfCableFrontends() > 0) )
        {
            tmp_delivery.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
        }

        if(OK == status)
        {
            break;
        }

        if((null_cons_desc_tag != (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
#ifndef ENABLE_USB_FRONTEND_SUPPORT
         && ( XCGetNumberOfDTTFrontends() > 0 )
#endif
        )
        {
#ifndef ENABLE_ISDBTb_SUPPORT
            tmp_delivery.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);

           /*CQ771834: Changes for ATSC terrestrial (CJH)*/
           if(OK != status)
           {
               tmp_delivery.tag = (UBYTE)DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM;
               status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
           }

           if(OK != status)
           {
               tmp_delivery.tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
               status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
           }
#else
           tmp_delivery.tag = (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM;
           status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
#endif /* !ENABLE_ISDBTb_SUPPORT */
        }

#else /* !MULTIPLE_DELIVERY_SYSTEM_SUPPORT  */
        status = GetDeliveryDescriptor (&tmp_srv_ref, &tmp_delivery);
#endif  /*MULTIPLE_DELIVERY_SYSTEM_SUPPORT */

    }while(0);

    /* If GetDeliveryDescriptor did not find the delivery descriptor then set the device_type to */
    /* that of the NULL_CONSUMER -- some routines that call this will find it useful */
    if (status != OK)
    {

#ifndef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    tmp_delivery.tag = null_cons_desc_tag;

#else
    tmp_delivery.tag = GetNULLConsumerDescriptorTag();

#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "XCGetDeviceTypeFromXLocator", "producer_del_tag[%d]", tmp_delivery.tag));

    switch (tmp_delivery.tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
        default:
            *device_type = PDT_SATFRONTEND;
        break;

        case DT_CABLE_DELIVERY_SYSTEM:
            *device_type = PDT_CABLEFRONTEND;
        break;

#ifndef ENABLE_ISDBTb_SUPPORT
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
#else
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
#endif /* !ENABLE_ISDBTb_SUPPORT */
            *device_type = PDT_DTTVFRONTEND;
        break;

        /* GET - IP  CQ1134276 */
        case DT_IP_DELIVERY_SYSTEM:
        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
            if( XCGetNumberOfIPFrontends() > 0 )
            {
                *device_type = PDT_IPFRONTEND;
            }
            else
            if( XCGetNumberOfNwfFrontends()  > 0 )
            {
                *device_type = PDT_MEMORYFRONTEND;
            }
            else
            {
                *device_type = PDT_UNSPECIFIED;
            }
        break;

        case DT_IP_NTW_TS_STREAMING:
        case DT_IP_NTW_NON_TS_STREAMING:
        case DT_IP_ABR_DELIVERY_SYSTEM:
            *device_type = PDT_MEMORYFRONTEND;
        break;

        /* GET - IP  CQ1134276 */
        case DT_IP_NTW_UDP_PLAYBACK:
            if( XCGetNumberOfIPFrontends() > 0 )
            {
                *device_type = PDT_IPFRONTEND;
            }
            else
            if( XCGetNumberOfNwfFrontends() > 0 )
            {
                *device_type = PDT_MEMORYFRONTEND;
            }
            else
            {
                *device_type = PDT_UNSPECIFIED;
            }
        break;

    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "XCGetDeviceTypeFromXLocator",
                       "*device_type = %d",*device_type));
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : XCGetDeviceTypeFromXLocatorAndFE
 *  Description   : Return the device type of producing XLocator and FE
 *
 *  Parameters    : xlocator of the producer and selected producer XFRONTEND_TYPE
 *  Changes       : device_type - fills in device type here
 *  Returns       : NOT_OK if unable to determine device type - otherwise OK
 *
 ******************************************************************************/
STATUS XCGetDeviceTypeFromXLocatorAndFE(const XLOCATOR *src_cfg, XFRONTEND_TYPE frontend_type, PRODUCER_DEV_TYPE *device_type)
{
    DVB_EVENT_REF dvb_event_ref = {0};
    TRANSPORT_REF transport_ref = {0};
    STATUS status = NOT_OK;
    UBYTE  desc_tag = 0;
    UBYTE desc_tag_list[MAX_DELIVERY_DESC_PER_TS] = {0};
    UBYTE desc_taglist_len = MAX_DELIVERY_DESC_PER_TS;
    UBYTE loop = 0;

    if((src_cfg->type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI)
    {
        ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);

        transport_ref.transport_stream_id  =  dvb_event_ref.transport_stream_id;
        transport_ref.original_network_id = dvb_event_ref.original_network_id;

        status = GetDeliveryDescriptorTag(&transport_ref, desc_tag_list, &desc_taglist_len);
        if(OK == status)
        {
            for(loop = 0; loop < desc_taglist_len; loop++)
            {
                desc_tag = desc_tag_list[loop];
                if(frontend_type == GetXTVTunerTypeFromCoreType(desc_tag))
                {
                    *device_type = ConvertAPIFETypeToCoreFEType(ConvertCoreDelTagToAPIFEType(desc_tag));
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetDeviceTypeFromXLocatorAndFE",
                        "frontend_type = %d , selected tag = 0x%x, *device_type = %d",
                        frontend_type, desc_tag, *device_type));
                    break;
                }
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCSetAVComponentAPIState
 *  Description   : Sets component status for A/V
 *
 *  Parameters    : BOOLEAN component_enabled
 *  Changes       : None.
 *  Returns       : OK
 *
 *   Added for  CQ 142899
 ******************************************************************************/

STATUS XCSetAVComponentAPIState (BOOLEAN component_enabled)
{
    UBYTE DeviceNo;

    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    for (DeviceNo= 0; DeviceNo < xc_num_decoders; DeviceNo++)
    {
        xc_decoders[DeviceNo].modules[CT_AUDIO]->api_component_enabled = component_enabled;
        xc_decoders[DeviceNo].modules[CT_VIDEO]->api_component_enabled = component_enabled;
#ifndef COMP_ENABLE_NEW_HANDLING
        /* with the new handling no need to disable the component. old way disable the component */
        if (component_enabled==FALSE)
        {
            RequestToStopDecoding( xc_decoders[DeviceNo].modules[CT_AUDIO]);
            RequestToStopDecoding(xc_decoders[DeviceNo].modules[CT_VIDEO]);
        }
#endif /* !COMP_ENABLE_NEW_HANDLING */
    }

 return(OK);
}

/*******************************************************************************
 *
 *  Function Name : XCGetVideoModule
 *  Description   : To get the video module address by giving decoder id
 *
 *  Parameters    : video decoder id
 *  Changes       : None.
 *  Returns       : Video Module
 *
 ******************************************************************************/
MODULE* XCGetVideoModule(unsigned int video_decoder_id)
{
    return(xc_decoders[video_decoder_id].modules[CT_VIDEO]);
}


/*********************************************************************
* Function: XCFileConvertHDIErrorToXconnError
*
* Description: Function to Convert HDI Error code To Xconn Error code
*
* Returns:     Void
*
*
* Parameters:[IN] HDI_STATUS error
*                 [OUT]XCONN_CONNECT_RESULT *xconn_error
*********************************************************************/

static void XCFileConvertHDIErrorToXconnError(HDI_STATUS error,
                                                   XCONN_CONNECT_RESULT *xconn_error)
{
    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "XCFileConvertHDIErrorToXconnError",
                       "HDI Error = %x",error));

#ifdef ENABLE_MR_DVR_CLIENT

    switch(error)
    {
        case HDISHIM_ERR_READ_ERROR:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;
        }
        break;

        case HDISHIM_ERR_NETWORK_READ_TIME_OUT:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT;
        }
        break;

        case HDISHIM_ERR_SERVER_CONNECTION_ERROR:
        {
            *xconn_error = XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR;
        }
        break;

        case HDISHIM_ERR_SERVER_ACCESS_FORBIDDEN:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN;
        }
        break;

        case HDISHIM_ERR_SERVER_BUSY:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED;
        }
        break;

        case HDISHIM_ERR_CLIENT_CONNECTION_FAILED:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED;
        }
        break;

        case HDISHIM_ERR_CLIENT_CONNECTION_LOST:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN;
        }
        break;

        default:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;
        }
        break;

    }


    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConvertHDIErrorToXconnError Exit",
                           "HDI Error = %x, xconn_error = %d",error, *xconn_error));
#endif
}


/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/*******************************************************************************
 *
 *  Function Name : XCGetAvailableDecoder
 *  Description   : Checks for decoder availability and returns decoder_id if available
 *
 *  Parameters    : *device_no
 *  Changes       : None.
 *  Returns       : *device_no
 *
 ******************************************************************************/
static STATUS XCGetAvailableDecoder(DEVICE_NO *pDevice_no, DECODER_TYPE decoder_type)
{
    STATUS status=NOT_OK;
    UBYTE decoder_no;

    if(pDevice_no != NULL)
    {
        for(decoder_no = 0;decoder_no < xc_num_decoders;decoder_no++)
        {
            if((DEVICE_UNALLOCATED == xc_decoders[decoder_no].cons.cons_device.dev_state)
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
                && (TRUE == CheckDecoderCapabilty(decoder_no, decoder_type))
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */
                )
            {
                *pDevice_no = decoder_no;
                status = OK;
                break;
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetAudioVideoDecoders
 *  Description   : Selects audio/video decoders from decoder matrix based on capability.
 *                        A/V decoder number is returned which is updated in context store corresponding
 *                        to the context id passed.
 *  Parameters    : context_id
 *  Changes       : None.
 *  Returns       : *dec_context
 *
 ******************************************************************************/
static STATUS XCGetAudioVideoDecoders(CONTEXT_ID context_id,DECODER_CONTEXT *dec_context, DECODER_TYPE decoder_type)
{
    STATUS status = NOT_OK;
    CONTEXT *context_data = NULL;
#if defined(CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039)|| defined(CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER)
    CONTEXT *default_context = NULL;
#endif /* CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039 & CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER */
    DEVICE_NO audio_decoder = INVALID_DEVICE;
    DEVICE_NO video_decoder = INVALID_DEVICE;
    UBYTE decoder_no;
    UBYTE start_indx;
    UBYTE end_indx;

    if((context_id != CONTEXT_ID_INVALID)&&(dec_context != NULL))
    {
        if(OK == CONTEXT_GetContextByID(context_id,&context_data))
        {
#if defined(CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039)
            /*
             * In BCM 7356 platform the transcoder device cannot be
             * connected to decoder 0.
             * To fix it, following change is done.
             */
            CONTEXT_GetDefaultContext(&default_context);

            if (default_context == context_data)
            {
                /* Physical Decoder 0 is reserved only for Main window. */
                start_indx  = 0;
                end_indx    = 1;
            }
            else
            {
                /* Other xconnections physical decoders other than decoder 0 is reserved. */
                start_indx  = 1;
                end_indx    = xc_num_decoders;
            }
#elif defined(CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER)
		    /*
             * In BCM 7252S platform the dual transcoder device should be
             * connected to decoder 2 & 3.
             */
			CONTEXT_GetDefaultContext(&default_context);

            if (default_context == context_data)
            {
                /* Physical Decoder 0 is reserved only for Main window. */
                start_indx  = 0;
                end_indx    = 1;
            }
            else
            {
                /* Other xconnections physical decoders other than decoder 0 is reserved. */
                start_indx  = 2;
                end_indx    = xc_num_decoders;
            }

#else
            start_indx  = 0;
            end_indx    = xc_num_decoders;
#endif /* CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039 & CORE_BCM_7252S_TRANSCODER_RESERVE_DECODER */

            video_decoder = context_data->decoder_context.video_decoder_nr[0];
            audio_decoder = context_data->decoder_context.audio_decoder_nr[0];

            if ((video_decoder != INVALID_DEVICE)
                &&((RESOURCE_AVAILABLE != f_av_decoder_matrix[video_decoder][VIDEO_DECODER_INDEX])
               || (!((video_decoder >= start_indx) &&(video_decoder < end_indx)))
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
               || (TRUE != CheckDecoderCapabilty(context_data->decoder_context.video_decoder_nr[0], decoder_type))
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */
                ))
            {
                video_decoder = INVALID_DEVICE;
                dec_context->video_decoder_nr[0] = INVALID_DEVICE;
                dec_context->no_video_decoders = 0;
            }
            if ((context_data->component_context.b_audio_allowed == FALSE)
                    || ((audio_decoder != INVALID_DEVICE)
                    &&(RESOURCE_AVAILABLE != f_av_decoder_matrix[audio_decoder][AUDIO_DECODER_INDEX]))
                    ||(!((audio_decoder >= start_indx) &&(audio_decoder < end_indx))))
            {
                audio_decoder = INVALID_DEVICE;
                dec_context->audio_decoder_nr[0] = INVALID_DEVICE;
                dec_context->no_audio_decoders = 0;
            }
            for(decoder_no=start_indx; decoder_no < end_indx; decoder_no++)
            {
                if((video_decoder == INVALID_DEVICE)&&(RESOURCE_AVAILABLE == f_av_decoder_matrix[decoder_no][VIDEO_DECODER_INDEX]))
                {
#ifdef ENABLE_DECODER_SELECTION_SUPPORT
                    if(TRUE == CheckDecoderCapabilty(decoder_no, decoder_type))
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */
                    {
                    video_decoder = decoder_no;
                }
                }
                if((context_data->component_context.b_audio_allowed == TRUE)
                    &&(audio_decoder == INVALID_DEVICE)
                    &&(RESOURCE_AVAILABLE == f_av_decoder_matrix[decoder_no][AUDIO_DECODER_INDEX]))
                {
                    audio_decoder = decoder_no;
                }
                if((video_decoder != INVALID_DEVICE)&&((context_data->component_context.b_audio_allowed == FALSE) || (audio_decoder != INVALID_DEVICE)))
                {
                    status = OK;
                    dec_context->video_decoder_nr[0] = video_decoder;
                    f_av_decoder_matrix[video_decoder][VIDEO_DECODER_INDEX] = RESOURCE_ALLOCATED;
                    dec_context->no_video_decoders = 1;
                    if (audio_decoder != INVALID_DEVICE)
                    {
                        dec_context->audio_decoder_nr[0] = audio_decoder;
                        f_av_decoder_matrix[audio_decoder][AUDIO_DECODER_INDEX] = RESOURCE_ALLOCATED;
                        dec_context->no_audio_decoders = 1;
                    }
                    break;
                }
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "XCGetAudioVideoDecoders",
                              "CONTEXT_GetContextByID failed for context_id: %u", context_id));
        }
    }
    return status;
}

#ifdef ENABLE_DECODER_SELECTION_SUPPORT
static BOOLEAN CheckDecoderCapabilty(UBYTE decoder_no, DECODER_TYPE decoder_type)
{
    BOOLEAN capable = FALSE;

    switch(decoder_type)
    {
        case XDECODER_TYPE_4K:
            if(xc_decoders[decoder_no].cons.cons_device.dev_sub_type & DEVICE_DECODER_4K)
            {
                capable = TRUE;
            }
            break;

        case XDECODER_TYPE_DEFAULT:
            {
                capable = TRUE;
            }
            break;

        default:
            break;
    }
    return (capable);
}
#endif /* ENABLE_DECODER_SELECTION_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : XCGetAudioDecoder
 *  Description   : Selects audio decoders from decoder matrix
 *  Parameters    : [IN]context_id
 *                  [OUT]DECODER_CONTEXT *
 *  Changes       : decoder context
 *  Returns       : OK/ NOT_OK
 *
 ******************************************************************************/
STATUS XCGetAudioDecoder(CONTEXT_ID context_id, DECODER_CONTEXT *dec_context)
{
    CONTEXT *context_data = NULL;
    STATUS status = NOT_OK;
    UBYTE decoder_no;

    if((context_id != CONTEXT_ID_INVALID) && (dec_context != NULL))
    {
        if(OK == CONTEXT_GetContextByID(context_id, &context_data))
        {
            for(decoder_no = 0; decoder_no < xc_num_decoders; decoder_no++)
            {
                if((context_data->component_context.b_audio_allowed == TRUE)
                    &&(RESOURCE_AVAILABLE == f_av_decoder_matrix[decoder_no][AUDIO_DECODER_INDEX]))
                {
                    dec_context->audio_decoder_nr[0] = decoder_no;
                    f_av_decoder_matrix[decoder_no][AUDIO_DECODER_INDEX] = RESOURCE_ALLOCATED;
                    dec_context->no_audio_decoders = 1;
                    status = OK;
                    break;
                }
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "XCGetAudioDecoder",
                              "CONTEXT_GetContextByID failed for context_id: %u", context_id));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCSetDecoderMatrix
 *  Description   : Populates audio/video decoder matrix based on capability.
 *
 *  Parameters    : decoder_no, capability
 *  Changes       : f_av_decoder_matrix
 *  Returns       : None
 *
 ******************************************************************************/
static void XCSetDecoderMatrix(DEVICE_NO decoder_no, ULONG capability)
{

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCSetDecoderMatrix","dec_no: %u capability: %u", decoder_no, capability));

    if(decoder_no < CORE_MAX_NUM_DECODERS)
    {
        f_av_decoder_matrix[decoder_no][VIDEO_DECODER_INDEX] = (capability & DEC_VIDEO) ? RESOURCE_AVAILABLE : RESOURCE_NOT_PRESENT;
        f_av_decoder_matrix[decoder_no][AUDIO_DECODER_INDEX] = (capability & DEC_AUDIO) ? RESOURCE_AVAILABLE : RESOURCE_NOT_PRESENT;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCResetDecoderMatrix
 *  Description   : Resets audio/video decoder matrix allocation.
 *
 *  Parameters    : decoder_no, capability
 *  Changes       : f_av_decoder_matrix
 *  Returns       : None
 *
 ******************************************************************************/
void XCResetDecoderMatrix(DEVICE_NO audio_dec_no, DEVICE_NO video_dec_no)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCResetDecoderMatrix","audio_dec_no: %u video_dec_no: %u", audio_dec_no, video_dec_no));

    if((video_dec_no < CORE_MAX_NUM_DECODERS) && (video_dec_no != INVALID_DEVICE))
    {
        f_av_decoder_matrix[video_dec_no][VIDEO_DECODER_INDEX] = RESOURCE_AVAILABLE;
    }

    if((audio_dec_no < CORE_MAX_NUM_DECODERS) && (audio_dec_no != INVALID_DEVICE))
    {
        f_av_decoder_matrix[audio_dec_no][AUDIO_DECODER_INDEX] = RESOURCE_AVAILABLE;
    }
}
/*******************************************************************************
 *
 *  Function Name : CORE_GetTunerUsed
 *  Description       : Returns the tuner associated with the given xconnection
 *
 *  Parameters       : IN: xconnection;  OUT: tuner number
 *
 *  Returns           : OK - Success
 *                      NOT_OK - Error
 *
 ******************************************************************************/
USHORT CORE_GetTunerUsed(XCONNECTION xconnection, DEVICE_NO *tuner_no)
{
    STATUS status=NOT_OK;
    CORE_CONNECTION *pccon;

    status = XCGetCoreConnection(xconnection,&pccon);

    if (status == OK)
    {
        if ((pccon->pprod != NULL)&& (pccon->state > XC_PENDING) && (pccon->xconnection == xconnection)
            && ((pccon->conn_type == XCONNTYPE_LIVE_VIEWING)
#ifdef ENABLE_USBCAM_SUPPORT
            || (pccon->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
#endif
            || (pccon->conn_type == XCONNTYPE_SCHEDULED_RECORD))
          )
        {
            *tuner_no = pccon->pprod->prod_device.dev_no;
            status = OK;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CORESetUSBHostController
 *  Description   : Drivers inform the CORE of the USB Host Controllers
 *                  contained within the STB
 *
 *  Parameters    : DEVICE_NO: USB Host Controller device number
 *                  HDI_USBHC_TYPE: USB Host Controller type
 *                  ULONG *: Pointer to the base register for the USB Host Controller
 *
 *  Returns       : OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if device_no is illegal.
 *                  FEATURE_NOT_SUPPORTED: if CORE does not support USB
 *
 ******************************************************************************/
HDI_STATUS CORESetUSBHostController(DEVICE_NO device_no, HDI_USBHC_TYPE hc_type, ULONG *reg_address_p)
{
HDI_STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_JUNGO_USB_SUPPORT
    USBDriverSupported = TRUE;
    status = MHCMWIF_ConfigureUsbHostController(device_no, hc_type, reg_address_p);
#endif
    return status;
}


#ifdef CDI
/*******************************************************************************
 *
 *  Function Name : COREGetProducerDevInfo
 *  Description   :
 *
 *  Parameters    : [IN] xconnection;
 *                  [OUT] PRODUCER_DEV_TYPE *prod_dev_type:     producer type
 *                    [OUT] PRODUCER_DEV_SUB_TYPE *prod_sub_type: producer subtype
 *
 *  Returns       : HDI_STATUS OK - Success
 *                             ERROR - Error
 *
 *
 ******************************************************************************/
HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn,
                   PRODUCER_DEV_TYPE *prod_dev_type,
                   PRODUCER_DEV_SUB_TYPE *prod_sub_type)
{
    HDI_STATUS ret_status = ERROR;

    if((prod_dev_type != NULL) && (prod_sub_type != NULL))
    {
        ret_status = GetProducerDevInfo(xconn, prod_dev_type, prod_sub_type);
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetProducerDevInfo
 *  Description   :
 *
 *  Parameters    : [IN] xconnection;
 *                  [OUT] PRODUCER_DEV_TYPE *prod_dev_type:     producer type
 *                  [OUT] PRODUCER_DEV_SUB_TYPE *prod_sub_type: producer subtype
 *
 *  Returns       : STATUS OK - Success
 *                         ERROR - Error
 *
 *
 ******************************************************************************/
static STATUS GetProducerDevInfo(XCONNECTION xconn,
                   PRODUCER_DEV_TYPE *prod_dev_type,
                   PRODUCER_DEV_SUB_TYPE *prod_sub_type)
{
    CORE_CONNECTION *pcc;
    STATUS ret_status = ERROR;
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;

#ifdef ENABLE_MS_SMOOTH_STREAMING
    XSTATUS xstatus = X_OK;
    XCONN_EXT_INFO_TYPE xcon_type;
    XCONN_EXT_INFO  xconn_ext_info;
#endif /* ENABLE_MS_SMOOTH_STREAMING */

    if((XCGetCoreConnection(xconn, &pcc) == OK) && (NULL != pcc->pprod))
    {
        *prod_dev_type = pcc->pprod->selected_fe;

        if(*prod_dev_type == PDT_MEMORYFRONTEND)
        {
            (void)XCGetNwProducerSubType(pcc, &nw_prod_sub_type);

            ret_status = OK;

            switch(nw_prod_sub_type)
            {
                case HTTP_TS_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_TS;
                    break;
                case HTTP_NONTS_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_NONTS;
                    break;
                case HTTP_NONTS_PLAYBACK_SECURE:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_NONTS_SECURE;
                    break;
                case HTTP_ABR_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_ABR;
                    break;
                /* ULive01170731-OTT VOD development in CORE */
                case HTTP_ABR_VOD_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_ABR_VOD;
#ifdef ENABLE_MS_SMOOTH_STREAMING
                        /* Get content delivery type using GetXconnExtendedInfo */
                        memset(&xconn_ext_info,0,sizeof(XCONN_EXT_INFO));
                        xstatus = X48_GetXconnExtendedInfo (pcc->xconnection,
                            ABR_VOD_CONFIG_INFO, &xconn_ext_info);
                        if (xstatus == OK)
                        {
                            if (xconn_ext_info.INFO.abrvod_param.delivery_type == CONTENT_DELIVERY_TYPE_SMOOTHABR)
                            {
                                *prod_sub_type = PRODUCER_DEV_SUB_TYPE_MSS_VOD;
                            }
                        }
                        else
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetProducerDevInfo",
                                    "Failed to get Delivery Type Info from XTV !!!!!"));
                        }
#endif /* ENABLE_MS_SMOOTH_STREAMING */
                    break;
                case IP_MULTICAST_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_IP_LIVE;
                    break;
                case IP_UDP_PLAYBACK:
                     *prod_sub_type = PRODUCER_DEV_SUB_TYPE_IP_VOD;
                     break;
                case STREAM_FROM_VERTICAL_DEVICE_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET;
                    break;
                default:
                    ret_status = ERROR;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL,
                                      INS_FILE_LINE,
                                      "GetProducerDevInfo",
                                      "Unknown producer device subtype"));
                    break;
            }
        }
        /* GET - IP  CQ1134276 */
        else
        if(*prod_dev_type == PDT_IPFRONTEND)
        {
            (void)XCGetIPProducerSubType(pcc, &nw_prod_sub_type);
            ret_status = OK;

            switch(nw_prod_sub_type)
            {
                case IP_UDP_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_IP_VOD;
                break;

                case IP_MULTICAST_PLAYBACK:
                    *prod_sub_type = PRODUCER_DEV_SUB_TYPE_IP_LIVE;
                break;

                default:
                    ret_status = ERROR;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL,
                                      INS_FILE_LINE,
                                      "GetProducerDevInfo",
                                      "Unknown producer device subtype"));
                    break;
            }
        }
        /* GET - IP  CQ1134276 */
        else
        {
            *prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
            ret_status = OK;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 * Function Name : GetTunerInfoByXconn
 * Description   : This function is used to get the frontend type and frontend sub type
 *                 by xconnection
 *
 * Parameters    : xconn (IN): Xconnection
 *                 fe_type (OUT): frontend type
 *                 fe_sub)type (OUT): frontend sub type
 * Changes       :
 * Returns       : OK - Success
 *                 ERROR - Failure
 ******************************************************************************/
STATUS GetTunerInfoByXconn (XCONNECTION xconn, FRONTEND_TYPE *fe_type,
    FRONTEND_SUB_TYPE *fe_sub_type)
{
    STATUS status = ERROR;
    PRODUCER_DEV_TYPE prod_dev_type = PDT_UNSPECIFIED;
    PRODUCER_DEV_SUB_TYPE prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    CORE_CONNECTION *pcc;
#endif

#ifdef ENABLE_USB_FRONTEND_SUPPORT
    /*CQ02386806*/
    /*In case of external tuner, this function may be called even when the tuner is not
    allocated to the xconnection, (ref APIGetDeviceInfoByXconnection). In such a case
    the pcc->prod will be null but it is not an error case, so return with status OK and
    default frontend type and subtype*/
    if((XCGetCoreConnection(xconn, &pcc) == OK) && (NULL == pcc->pprod))
    {
        status = OK;
    }
    else
#endif
    {
        status = GetProducerDevInfo(xconn, &prod_dev_type, &prod_sub_type);

        if (status == OK)
        {
            ConvertCoreFrontEndTypeToApiType(fe_type, prod_dev_type);
            ConvertCoreFrontEndSubTypeToApiSubType(fe_sub_type, prod_sub_type);
        }
    }
    return status;
}
#endif /* CDI */

#ifdef ENABLE_JUNGO_USB_SUPPORT
BOOLEAN COREGetUSBDriverSupportStatus(void)
{
    return USBDriverSupported;
}
#endif

/* CQ1120581 */
#if defined (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : FillCorePnPInfo
 *  Description   : Fills CORE PNO info
 *
 *  Parameters    : PnPEvent            : attach/detach event
 *                  pnp_device_info     : The device information structure given by the SHIM.
 *                  core_pnp_device_info: Structure to fill device information
 *
 *  Returns       : OK: the information has been stored properly.
 *                  NOT_OK: if there is a memory problem.
 ******************************************************************************/
static STATUS FillCorePnPInfo(OSW_PNP_DEV_EVENT pnp_event, const OSW_PNP_DEV_INFO *pnp_device_info, IP_PL_PNP_DEVICE_INFO *core_pnp_device_info)
{
    STATUS status = NOT_OK;
    ULONG device_name_length = 0;

    do
    {
        if((NULL == pnp_device_info) || (NULL == core_pnp_device_info))
        {
            RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"FillCorePnPInfo","NULL pointer"));
            break;
        }

        memset((void *)core_pnp_device_info->device_name, 0, MAX_DEVICE_NAME_LEN);

        if(OSW_BUS_TYPE_USB == pnp_device_info->bus_type)
        {
             /* CQ772473 */
            if (pnp_device_info->bus.usb.device_name != NULL)
            {
                device_name_length = (pnp_device_info->bus.usb.device_name_length > MAX_DEVICE_NAME_LEN) ? MAX_DEVICE_NAME_LEN : pnp_device_info->bus.usb.device_name_length;

                (void)memcpy((void *)core_pnp_device_info->device_name,
                            (void *)pnp_device_info->bus.usb.device_name,
                            device_name_length);

                memset((void *)f_usb_eth_dev_name, 0, MAX_DEVICE_NAME_LEN);

                memcpy(f_usb_eth_dev_name, pnp_device_info->bus.usb.device_name, device_name_length);
            }
            core_pnp_device_info->device_type = PNP_DEV_TYPE_USB;
        }
        else if(OSW_BUS_TYPE_RGMII == pnp_device_info->bus_type)
        {
            if (pnp_device_info->bus.rgmii_info.device_name != NULL)
            {
                device_name_length = (pnp_device_info->bus.rgmii_info.device_name_length > MAX_DEVICE_NAME_LEN) ? MAX_DEVICE_NAME_LEN : pnp_device_info->bus.rgmii_info.device_name_length;

                (void)memcpy((void *)core_pnp_device_info->device_name,
                            (void *)pnp_device_info->bus.rgmii_info.device_name,
                            device_name_length);
            }
            core_pnp_device_info->device_type = PNP_DEV_TYPE_RGMII;
        }

        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FillCorePnPInfo","dev name = %s",f_usb_eth_dev_name));

        core_pnp_device_info->pnp_event = (PNP_NW_DEV_EVENT)pnp_event;

        core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_NONE;

#ifdef ENABLE_WIFI_SUPPORT
        if( ( ( OSW_USB_DEV_TYPE_WIFI == pnp_device_info->bus.usb.usb_devtype ) &&
              ( OSW_BUS_TYPE_USB == pnp_device_info->bus_type ) ) ||
            ( ( OSW_DEV_TYPE_WIFI == pnp_device_info->bus.rgmii_info.devtype ) &&
              ( OSW_BUS_TYPE_RGMII == pnp_device_info->bus_type ) ) )
        {
            /* If device is wifi then sub device type is also wifi */
            core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_WIFI;
        }
        else
#endif /*ENABLE_WIFI_SUPPORT*/
        if(OSW_USB_DEV_TYPE_NETWORK == pnp_device_info->bus.usb.usb_devtype)
        {
            /* If device is wifi then sub device type is also wifi */
            core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_ETHERNET;
        }
        else
        if(pnp_device_info->bus.usb.device_class == CORE_USB_DEVICECLASS_CDC)
        {
            /* Identify the device type based on class, subclass and protocol */

            if((pnp_device_info->bus.usb.sub_class == CORE_USB_CDC_SUBCLASS_ECM) &&
               (pnp_device_info->bus.usb.protocol == CORE_USB_CDC_PROTOCOL_GSM))
            {
                core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM;
            }
            else if((pnp_device_info->bus.usb.sub_class == CORE_USB_CDC_SUBCLASS_ECM) &&
                    (pnp_device_info->bus.usb.protocol == CORE_USB_CDC_PROTOCOL_CDMA))
            {
                core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ECM;
            }
            else if((pnp_device_info->bus.usb.sub_class == CORE_USB_CDC_SUBCLASS_ACM) &&
                    (pnp_device_info->bus.usb.protocol == CORE_USB_CDC_PROTOCOL_GSM))
            {
                core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_USB_CDC_GSM_ACM;
            }
            else if((pnp_device_info->bus.usb.sub_class == CORE_USB_CDC_SUBCLASS_ACM) &&
                    (pnp_device_info->bus.usb.protocol == CORE_USB_CDC_PROTOCOL_CDMA))
            {
                core_pnp_device_info->sub_device_type = PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM;
            }
        }
        status = OK;
    }
    while(0);

    return status;
}
#endif /* (ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT) || (ENABLE_WIFI_SUPPORT) */
#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetCoreUSBTunerMode
 *  Description   : Function returns the tuner mode given the tuner type and
 *                  device number
 *
 *  Parameters    : OSW_USB_FRONTEND_TYPE usb_tuner_type
 *                  UBYTE tuner_num
 *
 *  Returns       : returns PNP_TUNER_MODE.
 *
 ******************************************************************************/
static PNP_TUNER_MODE GetCoreUSBTunerMode(OSW_USB_FRONTEND_TYPE usb_tuner_type,
                                             UBYTE tuner_num)
{
    HDI_STATUS hdi_status = NOT_OK;
    PNP_TUNER_MODE tuner_mode = TUNER_MODE_NONE;
    SAT_FRONT_END_CAPS sat_capability_p;
    DIGITAL_FRONTEND_CAPS terrestial_capability_p[XC_MAX_NUM_PRODUCERS]={{0}};

    switch (usb_tuner_type)
    {
        case OSW_USB_SATELLITE_FE:

            hdi_status = HDIGetSatCapabilityXt (tuner_num, &sat_capability_p);
            if ( hdi_status == OK )
            {
                if (sat_capability_p.dvbs2)
                {
                    tuner_mode |= TUNER_MODE_SAT_DVB_S2;
                }
                if (sat_capability_p.dvbs)
                {
                    tuner_mode |= TUNER_MODE_SAT_DVB_S;
                }
            }
        break;
        case OSW_USB_TERRESTRIAL_FE:

            hdi_status = HDIGetDigitalLockCapability(terrestial_capability_p);
            if (hdi_status == OK)
            {
                if (terrestial_capability_p[tuner_num].front_end_supported & DVB_TERRESTRIAL_SUPPORTED)
                {
                   tuner_mode |= TUNER_MODE_TERR_DVB_T;
                }
                if (terrestial_capability_p[tuner_num].front_end_supported & DVB_T2_TERRESTRIAL_SUPPORTED)
                {
                   tuner_mode |= TUNER_MODE_TERR_DVB_T2;
                }
                if (terrestial_capability_p[tuner_num].front_end_supported & ATSC_TERRESTRIAL_SUPPORTED)
                {
                   tuner_mode |= TUNER_MODE_TERR_DVB_ATSC;
                }
            }
        break;
        default:
            tuner_mode = TUNER_MODE_NONE;
        break;
    }

    if (hdi_status != OK)
    {
        /*!!debug message!!*/
    }

    return(tuner_mode);
}

/*******************************************************************************
 *
 *  Function Name : GetCoreUSBTunerType
 *  Description   : Function converts HDI tuner type to Core/App tuner type
 *
 *  Parameters    : OSW_USB_FRONTEND_TYPE usb_tuner_type
 *
 *  Returns       : returns PNP_FRONTEND_TYPE.
 *
 ******************************************************************************/
static FRONTEND_TYPE GetCoreUSBTunerType(OSW_USB_FRONTEND_TYPE usb_tuner_type)
{
    FRONTEND_TYPE core_usb_tuner_type;

    switch (usb_tuner_type)
    {
        case OSW_USB_SATELLITE_FE:
            core_usb_tuner_type = SATELLITE_FRONTEND;
        break;
        case OSW_USB_TERRESTRIAL_FE:
            core_usb_tuner_type = TERRESTRIAL_FRONTEND;
        break;
        case OSW_USB_CABLE_FE:
            core_usb_tuner_type = CABLE_FRONTEND;
        break;
        default:
            core_usb_tuner_type = INVALID_FRONTEND;
        break;
    }
    return(core_usb_tuner_type);

}

/*******************************************************************************
 *
 *  Function Name : ConvertHDIFrontEndTypeToCoreType
 *
 *  Description   : Converts the HDI frontend type to Core frontend type
 *
 *  Parameters    : IN: OSW_USB_FRONTEND_TYPE fe_type
 *                  OUT : XFRONTEND_TYPE *prod_type
 *
 *  Returns       : status OK
 *
 ******************************************************************************/
static STATUS ConvertHDIFrontEndTypeToCoreType(OSW_USB_FRONTEND_TYPE fe_type , PRODUCER_DEV_TYPE *prod_type)
{
    STATUS status = OK;

    switch (fe_type)
    {
        case OSW_USB_SATELLITE_FE:
        {
            *prod_type = PDT_SATFRONTEND;
        }
        break;

        case OSW_USB_TERRESTRIAL_FE:
        {
            *prod_type = PDT_DTTVFRONTEND;
        }
        break;

        case OSW_USB_CABLE_FE:
        {
            *prod_type = PDT_CABLEFRONTEND;
        }
        break;

        default:
            *prod_type = PDT_UNSPECIFIED;
        break;
    }
    return (status);

}

#endif /*ENABLE_USB_FRONTEND_SUPPORT*/

/*******************************************************************************
 *
 *  Function Name : GetXTVUSBTunerTypeFromAPIType
 *
 *  Parameters    : OSW_USB_FRONTEND_TYPE usb_tuner_type
 *
 *  Returns       : returns PNP_FRONTEND_TYPE.
 *
 ******************************************************************************/
XFRONTEND_TYPE GetXTVTunerTypeFromAPIType(FRONTEND_TYPE api_tuner_type)
{
    XFRONTEND_TYPE xtv_usb_tuner_type;

    switch (api_tuner_type)
    {
        case SATELLITE_FRONTEND:
            xtv_usb_tuner_type =  XSATELLITE_FRONTEND;
        break;
        case TERRESTRIAL_FRONTEND:
            xtv_usb_tuner_type = XTERRESTRIAL_FRONTEND;
        break;
        case CABLE_FRONTEND:
            xtv_usb_tuner_type = XCABLE_FRONTEND;
        break;
        case NWF_FRONTEND: /* NWF front end also considered as IP front end */
        case IP_FRONTEND:
            xtv_usb_tuner_type = XIP_FRONTEND;
        break;
        default:
            xtv_usb_tuner_type = XINVALID_FRONTEND;
        break;

    }
    return(xtv_usb_tuner_type);

}

#if defined (CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : GetCoreUSBDeviceType
 *  Description   : Function returns core usb device type based on device type
 *                  informed from the lower layers.
 *
 *  Parameters    : OSW_USB_DEV_TYPE:
 *
 *
 *  Returns       : returns core usb device type.
 *
 ******************************************************************************/
static PNP_DEVICE_TYPE_EX GetCoreUSBDeviceType(OSW_USB_DEV_TYPE usb_dev_type)
{
    PNP_DEVICE_TYPE_EX core_usb_class = PNP_DEVICE_TYPE_ANY;

    switch(usb_dev_type)
    {
        case OSW_USB_DEV_TYPE_MODEM:
            core_usb_class = PNP_DEVICE_CDC;
            break;
        case OSW_USB_DEV_TYPE_MSD:
            core_usb_class = PNP_DEVICE_MASS;
            break;
        case OSW_USB_DEV_TYPE_WIFI:
            core_usb_class = PNP_DEVICE_WIFI;
            break;
        case OSW_USB_DEV_TYPE_SOUND:
            core_usb_class = PNP_DEVICE_SOUND;
            break;
        case OSW_USB_DEV_TYPE_TUNER:
            core_usb_class = PNP_DEVICE_TUNER;
            break;
        case OSW_USB_DEV_TYPE_HID:
            core_usb_class = PNP_DEVICE_HID;
            break;
        case OSW_USB_DEV_TYPE_BLUETOOTH:
            core_usb_class = PNP_DEVICE_BLUETOOTH;
            break;
#ifdef ENABLE_USBCAM_SUPPORT
        case OSW_USB_DEV_TYPE_CAM:
            core_usb_class = PNP_DEVICE_CAM;
            break;
#endif /*ENABLE_USBCAM_SUPPORT*/
        default:
            core_usb_class = PNP_DEVICE_TYPE_ANY;
            break;
    }

    return (core_usb_class);
}

/*******************************************************************************
 *
 *  Function Name : GetCoreRGMIIDeviceType
 *  Description   : Function returns core rgmii device type based on device type
 *                  informed from the lower layers.
 *
 *  Parameters    : OSW_DEV_TYPE[IN]
 *
 *
 *  Returns       : returns core rgmii device type.
 *
 ******************************************************************************/
static PNP_DEVICE_TYPE_EX GetCoreRGMIIDeviceType(OSW_DEV_TYPE rgmii_dev_type)
{
    PNP_DEVICE_TYPE_EX core_rgmii_type = PNP_DEVICE_TYPE_ANY;

    switch(rgmii_dev_type)
    {
        case OSW_DEV_TYPE_WIFI:
            core_rgmii_type = PNP_DEVICE_WIFI;
            break;

        default:
            core_rgmii_type = PNP_DEVICE_TYPE_ANY;
            break;
    }

    return (core_rgmii_type);
}
/*******************************************************************************
 *
 *  Function Name : GetCorePnPBusType
 *  Description   : Function returns pnp bus type
 *
 *  Parameters    : ULONG: pnp bus type
 *
 *
 *  Returns       : returns pnp bus type.
 *
 ******************************************************************************/
static PNP_BUS_TYPE GetCorePnPBusType(OSW_BUS_TYPE bus_type)
{
    PNP_BUS_TYPE core_pnp_bus_type;

    switch(bus_type)
    {
        case OSW_BUS_TYPE_USB:
            core_pnp_bus_type = BUS_TYPE_USB;
            break;

        case OSW_BUS_TYPE_SATA:
            core_pnp_bus_type = BUS_TYPE_SATA;
            break;

        case OSW_BUS_TYPE_RGMII:
            core_pnp_bus_type = BUS_TYPE_RGMII;
            break;

        default:
            core_pnp_bus_type = BUS_TYPE_ANY;
            break;
    }

    return (core_pnp_bus_type);
}

/*******************************************************************************
 *
 *  Function Name : SetPnPDeviceState
 *  Description   : This function associates the given device state with
 *                  the device number.
 *
 *  Parameters    : USHORT device_no[IN], PNP_DEVICE_STATE dev_state[IN]
 *
 *  Returns       : void.
 *
 ******************************************************************************/
static void SetPnPDeviceState(USHORT device_no, PNP_DEVICE_STATE dev_state)
{
    UBYTE device_count = 0;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPnPDeviceState","dev_state %d device_no %d", dev_state, device_no));
    for (device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; device_count++)
    {
        if (device_no == gpnp_device_info[device_count].device_no)
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPnPDeviceState","device_count %d", device_count));
            f_pnp_device_state[device_count] = dev_state;
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetPnPDeviceState
 *  Description   : This function gets the device state associated with the
 *                  given device number.
 *
 *  Parameters    : USHORT device_no[IN], PNP_DEVICE_STATE *dev_state[OUT]
 *
 *  Returns       : void.
 *
 ******************************************************************************/
static void GetPnPDeviceState(USHORT device_no, PNP_DEVICE_STATE *dev_state)
{
    UBYTE device_count = 0;

    *dev_state = PNP_DEVICE_STATE_NONE;

    for (device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; device_count++)
    {
        if (device_no == gpnp_device_info[device_count].device_no)
        {
            *dev_state = f_pnp_device_state[device_count];
            break;
        }
    }
}

/*******************************************************************************
 *  Function Name : COREnotifyPnPDeviceInfo
 *  Description   : Drivers inform the CORE of the Plug and Play device connection/disconnection
 *                  and populate the device information structure.
 *
 *  Parameters    : PnPEvent: attach/detach event
 *                  device_no: device number allocated by the SHIM
 *                  hdiPnPDevinfo: The device information structure given by the SHIM.
 *
 *  Returns       : OK: the information has been stored properly.
 *                  NOT_OK: if there is a memory problem.
 ******************************************************************************/

OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info)
{
    /*CQ 966971: Type casted to remove the PC Lint warning*/
    OSW_STATUS ret_status = (OSW_STATUS)NOT_OK;
    STATUS status = OK;
    PNP_DEVICE_INFO_EX *PnPDevInfo = NULL;
    PL_PNP_DEVICE_STATUS_EX pnp_dev_status = {0};
    PL_PNP_DEVICE_STATUS_EX *pnp_dev_statusptr = NULL;

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    PNP_PARTITION_TYPE partition_type;
    ULONG num_of_partitions = 0;
    SVM_PL_NON_XTVFS_DEVICE_ATTACH_INFO pl_device_info = {0};
    ULONG device_name_length = 0;
    BOOLEAN non_xtvfs_event_posted = false;
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

    BOOLEAN post_event_to_app = TRUE;

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
    IP_PL_PNP_DEVICE_INFO payload;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    SVM_PL_EXTERNAL_FRONTEND_UPDATE pl_ext_frontend_update = {0};
#endif
#ifdef ENABLE_USBCAM_SUPPORT
SVM_PL_USB_CAM_ATTACH_INFO usbcam_device_info;
#endif

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","pnp_event %ld, device_no = %d", pnp_event, device_no));

    /*lint -e717*/
    do
    {
        /* CQ772473 */
        if (pnp_device_info == NULL)
        {
            RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","pnp_device_info is NULL"));
            break;
        }

        /* CQ1467704 */
        /* Avoid devices corresponds to unsupported bus type */
        if( (pnp_device_info->bus_type < OSW_BUS_TYPE_USB) ||
            (pnp_device_info->bus_type > OSW_BUS_TYPE_RGMII) )
        {
            RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","Unsupported Device Type"));
            break;
        }

        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","pnp_event %ld, device_no = %d", pnp_event, device_no));
        switch ((HDI_PNP_DEVICE_EVENT)pnp_event)
        {
            /*CQ 966971: Hot plugin support for  ESATA device*/
            case  DEVICE_EVENT_PLUGGED:
            {
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","DEVICE_EVENT_PLUGGED"));
                if(GetPnPDeviceSlotToUpdate(&PnPDevInfo, device_no, FALSE) == OK )
                {
                    /*copy the structure to static array*/
                    PnPDevInfo->bus_type = GetCorePnPBusType(pnp_device_info->bus_type);
                    PnPDevInfo->device_no = (UBYTE)device_no;
                    SetPnPDeviceState(device_no, PNP_DEVICE_STATE_UPDATING);

                    if ( ( PnPDevInfo->bus_type == BUS_TYPE_USB ) ||
                         ( PnPDevInfo->bus_type == BUS_TYPE_RGMII ) )
                    {
                        if (PnPDevInfo->bus_type == BUS_TYPE_USB)
                        {
                            /* CQ:ULive01941904: Blocking the device attached notification going to
                               Application, if device is not capable/ removed During Bootup.*/
                            status = UpdateUSBDeviceAttachInfo(pnp_device_info, PnPDevInfo, &pnp_dev_status);

#ifdef ENABLE_USB_FRONTEND_SUPPORT
                            /*If it is a tuner device and it is whitelisted then update the frontend array
                              with the received information*/
                            if ((OK == status) && (PNP_DEVICE_TUNER == PnPDevInfo->device_type) &&
                                (PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.whitelisted))
                            {

                                ConvertHDIFrontEndTypeToCoreType(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type,&pl_ext_frontend_update.tuner_type);
                                ConvertAPIFrontEndModeToCoreMode(GetCoreUSBTunerMode(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type,pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no),
                                             &pl_ext_frontend_update.tuner_mode);

                                pl_ext_frontend_update.event = DEVICE_EVENT_PLUGGED;
                                pl_ext_frontend_update.tuner_no = pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no;
                                pl_ext_frontend_update.min_freq = pnp_device_info->bus.usb.dev.tuner_info.min_freq;
                                pl_ext_frontend_update.max_freq = pnp_device_info->bus.usb.dev.tuner_info.max_freq;
                                if (OSQEasyPost(&pl_ext_frontend_update,sizeof(SVM_PL_EXTERNAL_FRONTEND_UPDATE),SVM_EV_QUEUE, SVM_TASK,
                                           SVM_TASK, SVM_EV_EXTERNAL_FRONTEND_UPDATE) == OK)
                                {
                                     RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo",
                                     "USB tuner attached! "));
                                }
                            }
#endif
                        }
                        else if( PnPDevInfo->bus_type == BUS_TYPE_RGMII )
                        {
                            /* CQ:ULive01941904: Blocking the device attached notification going to
                               Application, if device is not capable/ removed During Bootup.*/
                            status = UpdateRGMIIDeviceAttachInfo(pnp_device_info, PnPDevInfo, &pnp_dev_status);
                        }

/* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
                        if ((OK == status) && (PNP_DEVICE_TUNER != PnPDevInfo->device_type))
                        {
                            status = FillCorePnPInfo(pnp_event, pnp_device_info, &payload);
                            if(OK != status)
                            {
                                RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","FillCorePnPInfo fails"));
                            }

                            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","sub_device_type = %d",
                                                                                                        payload.sub_device_type));

                            ret_status = (OSW_STATUS)OSQEasyPost(&payload,
                                                                      sizeof(IP_PL_PNP_DEVICE_INFO),
                                                                      HTT_EV_QUEUE,
                                                                      OSGetTaskID(),
                                                                      HTT_TASK,
                                                                      IP_EV_PNP_NETWORK_DEVICE_UPDATE);
#ifdef ENABLE_WIFI_SUPPORT
                            if(payload.sub_device_type == PNP_SUB_DEV_TYPE_WIFI)
                            {
                                PnPDevInfo->device_type = PNP_DEVICE_WIFI;
                                pnp_dev_status.bus_type = pnp_device_info->bus_type;
                                pnp_dev_status.device_type = PnPDevInfo->device_type;
                                pnp_dev_status.action = DEVICE_ATTACH;
                                pnp_dev_status.device_no = device_no;
                            }
#endif/*ENABLE_WIFI_SUPPORT*/
                        }
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/
                    }
                    /*CQ 966971: Hot plugin support for  ESATA device*/
                    else if(PnPDevInfo->bus_type == BUS_TYPE_SATA)
                    {
                        UpdateESATADeviceAttachInfo(pnp_device_info, PnPDevInfo, &pnp_dev_status);
                    }
                    else
                    {
                        /* Support for other bus types */
                    }
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","DEVICE_EVENT_PLUGGED %d", PnPDevInfo->device_type));

#if defined (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT) || defined (ENABLE_USB_MEDIAPLAYBACK_SUPPORT)
                    if ((OK == status) && ((PNP_DEVICE_MASS == PnPDevInfo->device_type)
                        ||(PNP_DEVICE_TUNER == PnPDevInfo->device_type)))
                    {

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                        if(f_xconmgr_initialised == TRUE)
                        {
                            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","f_xconmgr_initialised"));
                            /*for internal HDD validation not required*/
                            if ((PnPDevInfo->bus_type != BUS_TYPE_SATA) && (PnPDevInfo->bus_type != BUS_TYPE_ESATA))
                            {
                                device_name_length = strlen ( pnp_device_info->bus.usb.device_name );

                                /* If the device is Non - XTVFS, the notification to XTV is delayed till
                                                            * the user takes a decision whether to use the disk for media playback or
                                                            * for pvr functionality
                                                            * Also the partition info is stored so that in case the user selects the
                                                            * device to be used for PVR functionality, the device information needs
                                                            * to be registered with XTV through NotifyXTV
                                                        */

                                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","%s", pnp_device_info->bus.usb.device_name));
                                if(device_name_length >= PARTITION_NAME_MAX_LENGTH)
                                {
                                    device_name_length = PARTITION_NAME_MAX_LENGTH -1;
                                }
                                (void)memcpy(pl_device_info.device_name, pnp_device_info->bus.usb.device_name, device_name_length);
                                pl_device_info.device_name[device_name_length + 1] = '\0';
                                pl_device_info.dev_name_length = device_name_length;
                                pl_device_info.PnPDevInfo = PnPDevInfo;
                                pnp_dev_statusptr = APIMalloc(sizeof(pnp_dev_status));
                                if(pnp_dev_statusptr != NULL)
                                {
                                    *pnp_dev_statusptr = pnp_dev_status;
                                }
                                pl_device_info.pnp_dev_status = pnp_dev_statusptr;
                                if ((ret_status = (OSW_STATUS)OSQEasyPost(&pl_device_info,sizeof(SVM_PL_NON_XTVFS_DEVICE_ATTACH_INFO),
                                                    SVM_EV_QUEUE, SVM_TASK,
                                                    SVM_TASK, SVM_EV_MASS_STORAGE_DEVICE_ATTACH_NOTIFICATION)) == OK)
                                {
                                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo",
                                    "Posting event for mass storage device success"));
                                }
                                else
                                {
                                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo",
                                    "Posting event for mass storage device failed"));
                                }
                            }
                            else
                            {
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
                                /*for internal HDD notify XTV*/
                                f_post_pnp_event_to_xtv = TRUE;
                                NotifyXTV(PnPDevInfo, DEVICE_EVENT_PLUGGED);
#endif
                            }
                        }
                        else
                        {
                            ret_status = (OSW_STATUS)OK;
                            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","XCON MGR not initialised"));
                        }
#else
                        /*CQ 966971: Hot plugin support for  ESATA device*/
                        NotifyXTV(PnPDevInfo, DEVICE_EVENT_PLUGGED);
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
                    }
#ifdef ENABLE_USBCAM_SUPPORT
                    if ((OK == status) && (PnPDevInfo->device_type == PNP_DEVICE_CAM))
                    {
                        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","PnPDevInfo->device_type %d",
                                               PnPDevInfo->device_type));
                            usbcam_device_info.device_type = PnPDevInfo->device_type;
                            usbcam_device_info.isCAM_detected = TRUE;
                            ret_status = (OSW_STATUS)OSQEasyPost(&usbcam_device_info,sizeof(SVM_PL_USB_CAM_ATTACH_INFO),
                                                    SVM_EV_QUEUE, SVM_TASK,
                                                    SVM_TASK, SVM_EV_USB_CAM_ATTACH_NOTIFICATION);
                    }
#endif /*ENABLE_USBCAM_SUPPORT*/

#endif/*ENABLE_USB_XTVLITE_SUPPORT | ENABLE_USB_FRONTEND_SUPPORT*/
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                    if (!(PNP_DEVICE_MASS == PnPDevInfo->device_type))
                    {
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
                        if (OK == status)
                        {
                            /* The device state is made as UPDATED, if the device is capabale and all the
                            device information is completely updated.and ready to notify */
                            SetPnPDeviceState(device_no, PNP_DEVICE_STATE_UPDATED);

#ifdef ENABLE_BLUETOOTH_SUPPORT
                            if ((f_notify_bluetooth == TRUE) && ((OK == status) && (PNP_DEVICE_BLUETOOTH == PnPDevInfo->device_type)))
                            {
                                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","calling BTM_PlugableDeviceStatus pnp_dev_status.bus_type = %d", pnp_dev_status.bus_type));
                                BTM_PlugableDeviceStatus(&pnp_dev_status);
                            }
#endif /*ENABLE_BLUETOOTH_SUPPORT*/

#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
                            /*CQ 966971: Type casted to remove the PC Lint warning*/
#ifdef ENABLE_BLUETOOTH_SUPPORT
                            if(PNP_DEVICE_BLUETOOTH == PnPDevInfo->device_type)
                            {
                                post_event_to_app = FALSE;
                            }
#endif /*ENABLE_BLUETOOTH_SUPPORT*/
                            if(post_event_to_app == TRUE)
                            {
                                ret_status = (OSW_STATUS)NotifyAPP(&pnp_dev_status, DEVICE_EVENT_PLUGGED);
                            }
#endif
                        }
                        else
                        {
                            /* Need to make the device state as INITIALIZED, if the device is not capabale.*/
                            SetPnPDeviceState(device_no, PNP_DEVICE_STATE_INITIALIZED);
                            /* Need to free the device slot, if the device is not capabale.*/
                            PnPDevInfo->device_type = PNP_DEVICE_TYPE_ANY;
                        }
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                    }
                    else
                    {
                        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","Mass Storage is handled in the Event"));
                    }
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

#ifdef ENABLE_TEVEL_SENSOR
                    /*Post to MW client*/
                    NotifyMWClient(&pnp_dev_status, DEVICE_EVENT_PLUGGED);
#endif
                }
            }
            break;
            /*CQ 966971: Hot plugin support for  ESATA device*/
            case  DEVICE_EVENT_UNPLUGGED:
            {
                /*CQ 966971: Hot plugin support for  ESATA device*/
                if (GetPnPDeviceSlotToUpdate(&PnPDevInfo, device_no, TRUE) == OK)
                {
                    PnPDevInfo->bus_type = GetCorePnPBusType(pnp_device_info->bus_type);
                    PnPDevInfo->device_no = device_no;
                    SetPnPDeviceState(device_no, PNP_DEVICE_STATE_UPDATING);

                    if ((PnPDevInfo->bus_type == BUS_TYPE_SATA) && (pnp_device_info->bus.sata_info.features == DEVICE_IS_REMOVABLE))
                    {
                        PnPDevInfo->bus_type = BUS_TYPE_ESATA;
                        PnPDevInfo->device_type = PNP_DEVICE_MASS;
                    }
                    pnp_dev_status.bus_type = PnPDevInfo->bus_type;
                    pnp_dev_status.device_type = PnPDevInfo->device_type;
                    pnp_dev_status.action = DEVICE_DETACH;
                    pnp_dev_status.device_no = device_no;
#ifdef ENABLE_USB_FRONTEND_SUPPORT

                    if (PNP_DEVICE_TUNER == PnPDevInfo->device_type)
                    {
                        /*Payload to post to App*/
                        pnp_dev_status.device_info.usb_tuner.usb_tuner_type =  GetCoreUSBTunerType(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type);
                        pnp_dev_status.device_info.usb_tuner.whitelisted =
                                        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.whitelisted;
                        pnp_dev_status.device_info.usb_tuner.usb_tuner_mode =
                                        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_mode;
                        pnp_dev_status.device_info.usb_tuner.usb_tuner_no =
                                        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_no;

                        if((PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.whitelisted))
                        {
                            ConvertHDIFrontEndTypeToCoreType(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type,&pl_ext_frontend_update.tuner_type);
                                           ConvertAPIFrontEndModeToCoreMode(GetCoreUSBTunerMode(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type,pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no),
                                     &pl_ext_frontend_update.tuner_mode);


                            /*Payload to post to SVM task to update tuner info*/
                            pl_ext_frontend_update.event = DEVICE_EVENT_UNPLUGGED;
                            pl_ext_frontend_update.tuner_no = pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no;
                            pl_ext_frontend_update.min_freq = pnp_device_info->bus.usb.dev.tuner_info.min_freq;
                            pl_ext_frontend_update.max_freq = pnp_device_info->bus.usb.dev.tuner_info.max_freq;

                            if (OSQEasyPost(&pl_ext_frontend_update,sizeof(SVM_PL_EXTERNAL_FRONTEND_UPDATE),SVM_EV_QUEUE, SVM_TASK,
                            SVM_TASK, SVM_EV_EXTERNAL_FRONTEND_UPDATE) == OK)
                            {
                                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo",
                                "USB tuner detached! "));
                            }
                        }
                    }
#endif
#ifdef ENABLE_HID_SUPPORT
                        if(PNP_DEVICE_HID == PnPDevInfo->device_type)
                        {
                            pnp_dev_status.device_info.usb_hid.device_class = PnPDevInfo->device_info.usb_device_info.device_class;
                            pnp_dev_status.device_info.usb_hid.protocol = PnPDevInfo->device_info.usb_device_info.protocol;
                            memcpy(pnp_dev_status.device_info.usb_hid.device_name, PnPDevInfo->device_info.usb_device_info.device_name,MAX_LENGTH_DEVICE_NAME);
                        }
#endif /* ENABLE_HID_SUPPORT */

                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","DEVICE_EVENT_UNPLUGGED"));
#ifdef ENABLE_USBCAM_SUPPORT
                     if (PnPDevInfo->device_type == PNP_DEVICE_CAM )
                     {
                             /*Uninitialize USB CAM*/
                             usbcam_device_info.device_type = PnPDevInfo->device_type;
                             usbcam_device_info.isCAM_detected = FALSE;
                             ret_status = (OSW_STATUS)OSQEasyPost(&usbcam_device_info,sizeof(SVM_PL_USB_CAM_ATTACH_INFO),
                                                     SVM_EV_QUEUE, SVM_TASK,SVM_TASK, SVM_EV_USB_CAM_ATTACH_NOTIFICATION);

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                            (void)RemoveDeviceInfoFromPartitionList(PnPDevInfo->device_no);
#endif/*ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV*/
                     }
#endif/*ENABLE_USBCAM_SUPPORT*/

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
                    if(PNP_DEVICE_TUNER != PnPDevInfo->device_type)
                    {
                        RESMGR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                                   "CORENotifyPnPDeviceInfo",
                                   "USB DEVICE UNPLUGGED-ifname: %s ",
                                    payload.device_name));

                        status = FillCorePnPInfo(pnp_event, pnp_device_info, &payload);
                        if(OK != status)
                        {
                            RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","FillCorePnPInfo fails"));
                        }

                        ret_status = (OSW_STATUS)OSQEasyPost(&payload,
                                                                 sizeof(IP_PL_PNP_DEVICE_INFO),
                                                                 HTT_EV_QUEUE,
                                                                 OSGetTaskID(),
                                                                 HTT_TASK,
                                                                 IP_EV_PNP_NETWORK_DEVICE_UPDATE);
                    }
#endif
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","DEVICE_EVENT_UNPLUGGED"));

#if defined (ENABLE_USB_XTVLITE_SUPPORT)  || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT) || defined (ENABLE_USB_MEDIAPLAYBACK_SUPPORT)
                    if(PNP_DEVICE_MASS == PnPDevInfo->device_type
                    || PNP_DEVICE_TUNER == PnPDevInfo->device_type)
                    {
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV

                        /* If the device is of NON- XTVFS format, there is no need to notify XTV */
                        ret_status =  CorePnPCheckDevicePartitionType(PnPDevInfo->device_no , &partition_type);
                        if((partition_type != PNP_PARTITION_TYPE_XTV) && (ret_status == OK))
                        {
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
                            f_post_pnp_event_to_xtv = FALSE;
#endif
                            ret_status= CorePnPUnMountDevice(PnPDevInfo->device_no);
                        }
                        else
                        {
                            (void)RemoveDeviceInfoFromPartitionList(PnPDevInfo->device_no);
                        }
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

                        /*CQ 966971: Hot plugin support for  ESATA device*/
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
                    NotifyXTV(PnPDevInfo, DEVICE_EVENT_UNPLUGGED);
#endif
                    }
#endif /*ENABLE_USB_XTVLITE_SUPPORT || ENABLE_USB_FRONTEND_SUPPORT*/
                   /*
                             * updating bus_type to BUS_TYPE_ANY before posting unplug event to app to avoide returning
                             * wrong value for number of pnp device quire on unplug event notification to app.
                             */
#ifndef WIFI_DEFER_RESET
                    PnPDevInfo->bus_type = BUS_TYPE_ANY;
#endif

#ifdef WIFI_DEFER_RESET
                    /* Defer the reset of the device type only if the device type is not WIFI */
                    if(PnPDevInfo->device_type != PNP_DEVICE_WIFI)
                    {
                        PnPDevInfo->bus_type = BUS_TYPE_ANY;
                    }
#endif

                    /* Updating the device state to UPDATED, so that Detach notification is posted to APPtask
                     * Since NotifyApp() will notify, only if the device state is UPDATED
                     */
                    SetPnPDeviceState(device_no, PNP_DEVICE_STATE_UPDATED);

#ifdef ENABLE_BLUETOOTH_SUPPORT
                    if ((f_notify_bluetooth == TRUE) && ((OK == status) && (PNP_DEVICE_BLUETOOTH == PnPDevInfo->device_type)))
                    {
                        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","calling BTM_PlugableDeviceStatus pnp_dev_status.bus_type = %d", pnp_dev_status.bus_type));
                        BTM_PlugableDeviceStatus(&pnp_dev_status);
                    }
#endif /*ENABLE_BLUETOOTH_SUPPORT*/

                    /*CQ 966971: Type casted to remove the PC Lint warning*/
#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
                    ret_status = (OSW_STATUS)NotifyAPP(&pnp_dev_status, DEVICE_EVENT_UNPLUGGED);
#endif

                    /* Updating the device state to of a detached device INITIALIZED, which means device slot if freed */
#ifndef WIFI_DEFER_RESET
                    SetPnPDeviceState(pnp_dev_status.device_no, PNP_DEVICE_STATE_INITIALIZED);
#endif
#ifdef WIFI_DEFER_RESET
			/* Defer the reset of the device state only if the device type is not WIFI */
		    if(PnPDevInfo->device_type != PNP_DEVICE_WIFI)
		    {
			    SetPnPDeviceState(pnp_dev_status.device_no, PNP_DEVICE_STATE_INITIALIZED);
		    }
#endif
#ifdef ENABLE_TEVEL_SENSOR
                    /*Post to MW client*/
                    NotifyMWClient(&pnp_dev_status, DEVICE_EVENT_UNPLUGGED);
#endif
                }
            }
            break;
        }

    }while(FALSE);
    /*lint +e717*/

    return ret_status;
}

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
/*******************************************************************************
 *  Function Name : RetrieveFreePnPDeviceSlot
 *
 *  Description   : Retrieves the free slot to fill in the device info
 *
 *  Parameters    : None
 *
 *  Returns       : PNP_PARTITION_INFO
 *
 ******************************************************************************/
PNP_PARTITION_INFO* RetrieveFreePnPDeviceSlot(void)
{
    UBYTE device_count = 0;
    PNP_PARTITION_INFO* partition_info = NULL;

    for(device_count = 0; device_count < PNP_MAX_NUMBER_OF_MEDIA_DEVICES; device_count++)
    {
        if(false == f_partition_info[device_count].slot_used)
        {
            partition_info = &f_partition_info[device_count];
            break;
        }
    }

    return partition_info;
}

/*******************************************************************************
 *  Function Name : RetrievePnPDeviceInfo
 *
 *  Description   : This is used to retrieve the device information for the
 *                  connecetd device based on the device number
 *
 *  Parameters    : device_number
 *
 *  Returns       : PNP_PARTITION_INFO
 *
 ******************************************************************************/
PNP_PARTITION_INFO* RetrievePnPDeviceInfo( UBYTE device_number)
{
    UBYTE device_count = 0;
    PNP_PARTITION_INFO *partition_info = NULL;

    for(device_count = 0; device_count < PNP_MAX_NUMBER_OF_MEDIA_DEVICES; device_count++)
    {
        if((true == f_partition_info[device_count].slot_used) &&
            ((f_partition_info[device_count].PnPDevInfo)->device_no == device_number))
        {
            partition_info = &f_partition_info[device_count];
            break;
        }
    }

    return partition_info;
}

/*******************************************************************************
 *  Function Name : RemoveDeviceInfoFromPartitionList
 *
 *  Description   : This is used to remove the device info based on the device number
 *
 *  Parameters    : device_number
 *
 *  return        : status OK, NOT_OK
 *
 ******************************************************************************/
STATUS RemoveDeviceInfoFromPartitionList(UBYTE device_number)
{
    STATUS status = NOT_OK;
    UBYTE device_count = 0;

    for(device_count = 0; device_count < PNP_MAX_NUMBER_OF_MEDIA_DEVICES; device_count++)
    {
        if((true == f_partition_info[device_count].slot_used) &&
            ((f_partition_info[device_count].PnPDevInfo)->device_no == device_number))
        {
            memset(&f_partition_info[device_count], 0, sizeof(PNP_PARTITION_INFO));
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : RemoveDeviceInfoFromPartitionList
 *
 *  Description   : This is used to to check whether device connected is used
 *                  as pvr or non_pvr
 *
 *  param[in]      UBYTE ..............    device_number
 *  param[out]     PNP_PARTITION_TYPE .....partition_type
 *
 *  return        : status OK, NOT_OK
 *
 ******************************************************************************/
STATUS CorePnPCheckDevicePartitionType(UBYTE device_number , PNP_PARTITION_TYPE *partition_type)
{
    STATUS status = OK;
    PNP_PARTITION_INFO *partition_found = NULL;

    partition_found = RetrievePnPDeviceInfo(device_number);
    if(partition_found)
    {
        *partition_type = partition_found->partition_type;
    }
    else
    {
        *partition_type = PNP_PARTITION_TYPE_XTV;
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : CorePnPNotifyDeviceConnectedIsPVR
 *
 *  Description    Once the user selects the device to be used for PVR functionality,
 *                 the device information should be passed on tio XTV. this functionality is
 *                 handled here.
 *
 *  param[in]      UBYTE .device_number
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
STATUS CorePnPNotifyDeviceConnectedIsPVR( UBYTE device_number )
{
    PNP_PARTITION_INFO *partition_found = NULL;
    STATUS status = NOT_OK;

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
    partition_found = RetrievePnPDeviceInfo(device_number);
    if ((partition_found)
#ifdef ENABLE_USBCAM_SUPPORT
        && (CheckUsbCamPresence() == FALSE)
#endif
        )
    {
        f_post_pnp_event_to_xtv = TRUE;
        NotifyXTV(partition_found->PnPDevInfo, DEVICE_EVENT_PLUGGED);
        partition_found->partition_type = PNP_PARTITION_TYPE_XTV;
        status = OK;
    }
    else
    {
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","Unable to Find Device In List device_no = %d",device_number));
    }
#endif

    return status;
}
#endif
/****************************************************************************
 *
 *  Function Name : CoreRetrieveDevicePartitionType
 *
 *  Description    Retrieves the device partition type based on the hex values
 *                 recieved from partition table
 *
 *  param[in]      Partition Sub type recieved from partion table
 *  param[out]     Partition type
 *
 *  return        None
 *
 ******************************************************************************/
PNP_PARTITION_TYPE CoreRetrieveDevicePartitionType(PNP_PARTITION_SUB_TYPE partition_sub_type)
{
    PNP_PARTITION_TYPE partition_type = PNP_PARTITION_TYPE_NONE;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRetrieveDevicePartitionType","partition_sub_type %d", partition_sub_type));

    switch(partition_sub_type)
    {
        case PNP_PARTITION_SUB_TYPE_FAT16:
        {
            partition_type = PNP_PARTITION_TYPE_FAT16;
        }
        break ;

        case PNP_PARTITION_SUB_TYPE_FAT32_0B:
        case PNP_PARTITION_SUB_TYPE_FAT32_CB:
        case PNP_PARTITION_SUB_TYPE_FAT32_CC:
        case PNP_PARTITION_SUB_TYPE_FAT32_DB:
        case PNP_PARTITION_SUB_TYPE_FAT32_0C:
        case PNP_PARTITION_SUB_TYPE_FAT32_1B:
        case PNP_PARTITION_SUB_TYPE_FAT32_1C:
        case PNP_PARTITION_SUB_TYPE_FAT32_7C:
        case PNP_PARTITION_SUB_TYPE_FAT32_7D:
        case PNP_PARTITION_SUB_TYPE_FAT32_8B:
        case PNP_PARTITION_SUB_TYPE_FAT32_8C:
        case PNP_PARTITION_SUB_TYPE_FAT32_97:
        case PNP_PARTITION_SUB_TYPE_FAT32_98:
        {
            partition_type = PNP_PARTITION_TYPE_FAT32;
        }
        break;

        case PNP_PARTITION_SUB_TYPE_LINUX:
        {
            partition_type = PNP_PARTITION_TYPE_EXT2;

        }
        break;

        case PNP_PARTITION_SUB_TYPE_LINUX_PLAIN_TEXT:
        {
            partition_type = PNP_PARTITION_TYPE_EXT3;

        }
        break;

        default:
        break;
    }

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRetrieveDevicePartitionType",
                    "partition_sub_type %d partition_type %d",
                    partition_sub_type, partition_type));

    return partition_type;
}

#if defined (ENABLE_USB_MEDIAPLAYBACK_SUPPORT) || defined (ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV)
/****************************************************************************
 *
 *  Function Name : ActionSVMHandleMassStorageDeviceAttachNotification
 *
 *  Description   : Handles the non-xtvfs device notification asynchronusly.
 *
 *  param[in]      Payload
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
STATUS ActionSVMHandleMassStorageDeviceAttachNotification(void * payload)
{
    STATUS status = NOT_OK;
    SVM_PL_NON_XTVFS_DEVICE_ATTACH_INFO* device_info = (SVM_PL_NON_XTVFS_DEVICE_ATTACH_INFO *)payload;
    PNP_DEVICE_INFO_EX *pnp_device_info;
    PL_PNP_DEVICE_STATUS_EX pnp_device_status;
    SHIMDeviceName device_name = {0};
#ifdef ENABLE_USBCAM_SUPPORT
    BOOLEAN usb_cam_status;
#endif

    pnp_device_info = (PNP_DEVICE_INFO_EX*)device_info->PnPDevInfo;
    pnp_device_status = *(PL_PNP_DEVICE_STATUS_EX*)device_info->pnp_dev_status;
    APIFree(device_info->pnp_dev_status);

    device_name.name = device_info->device_name;
    device_name.length = device_info->dev_name_length;

#ifdef ENABLE_USBCAM_SUPPORT
    usb_cam_status = CheckUsbCamPresence();
    /*  if USB CAM not present then do CORESetPnpDeviceInfo otherwise ignore it.
     */
    if(usb_cam_status == FALSE)
#endif
   {
          status = CORESetPnpDeviceInfo(device_name,pnp_device_info, &pnp_device_status);
   }
    return status;
}
#endif

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
/****************************************************************************
 *
 *  Function Name : IsXTVPartitionPresent
 *
 *  Description   : Verifies whether XTV Partition is present in device or not.
 *
 *  param[in]      device_name - name of device
 *                 num_of_partitions - partition count
 *  return        BOOLEAN
 *                true - if xtvfs is present,
 *                false - if it is non xtvfs device
 *
 ******************************************************************************/

static BOOLEAN IsXTVPartitionPresent(SHIMDeviceName device_name, ULONG num_of_partitions)
{
    ULONG partition_index;
    OSW_STATUS ret_status = (OSW_STATUS)NOT_OK;
    OSW_STORAGE_PARTITION_INFO partition_info = { 0 };
    char devname_buffer[DEVICE_NAME_MAX_LENGTH] = {0};
    BOOLEAN xtv_present = FALSE;
    PNP_PARTITION_TYPE partition_type = PNP_PARTITION_TYPE_NONE;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsXTVPartitionPresent","Entry"));

    partition_info.deviceName.name = devname_buffer;
    partition_info.deviceName.length = DEVICE_NAME_MAX_LENGTH;

    if(num_of_partitions > 0)
    {
        for( partition_index=0; partition_index < num_of_partitions;partition_index++)
        {
            ret_status = OSW_StoreGetPartitionInfo(device_name, partition_index, &partition_info);
            partition_type = CoreRetrieveDevicePartitionType(partition_info.type);
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsXTVPartitionPresent","dev %s par %s type %d par_type %d",
                device_name.name, partition_info.deviceName.name, partition_info.type, partition_type));

            /* CoreRetrieveDevicePartitionType() returns standard partition types only.
             * It does not return XTV, since it is non standard type, even though the
             * partition type is known and is '1'.
             * So, check with XTV only if the function returns PNP_PARTITION_TYPE_NONE .
             * We found an issue with XTVFS_Mount() if ext2 is given for checking,
             * so avoiding standard partitions.
             */
            if((partition_type == PNP_PARTITION_TYPE_NONE) &&
                (COREIsDeviceXtvFS(device_name.name, partition_info.deviceName.name) == TRUE))
            {
                xtv_present = TRUE;
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsXTVPartitionPresent","This is XTV Partition"));
                break;
            }
        }
    }
    else
    {
        if(COREIsDeviceXtvFS(device_name.name, device_name.name) == TRUE)
        {
            xtv_present = TRUE;
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsXTVPartitionPresent","This is XTV Partition"));
        }
    }

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsXTVPartitionPresent","Exit"));
    return xtv_present;
}
#endif

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
/****************************************************************************
 *
 *  Function Name : CORESetPnpDeviceInfo
 *
 *  Description   : If the device connected is non - xtv, then the device partition info is
 *                  retrieved and stored so that if the user in cases selects this device
 *                  to be used for the PVR functionality, this device info will be used to
 *                  notify XTV about the device being connected which was deferred earlier
 *
 *  param[in]      device_name - Device name
 *  param[in]      PnPDevInfo   - Device info
 *  param[in]      pnp_dev_status - pnp dev status
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
static STATUS CORESetPnpDeviceInfo(SHIMDeviceName device_name, PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX* pnp_dev_status)
{
    OSW_STORAGE_PARTITION_INFO partition_info = { 0 };
    OSW_STATUS ret_status = (OSW_STATUS)NOT_OK;
    STATUS status = NOT_OK;
    ULONG num_of_partitions = 0,partition_index;
    char devname_buffer[DEVICE_NAME_MAX_LENGTH] = {0};
    PNP_PARTITION_INFO* partition_element = NULL;

    RESMGR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CORESetPnpDeviceInfo","Entry"));

    if((device_name.name != NULL) && (NULL != PnPDevInfo))
    {
        ret_status = OSW_StoreGetNumberOfPartitions(device_name, &num_of_partitions);
        partition_info.deviceName.name = &devname_buffer;
        partition_info.deviceName.length = DEVICE_NAME_MAX_LENGTH;
        if ( ret_status == 0 )
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","num_of_partitions %d", num_of_partitions));
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
            if(IsXTVPartitionPresent(device_name, num_of_partitions))
            {
                f_post_pnp_event_to_xtv = TRUE;
                status = OK;
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","Notify XTV now"));
                NotifyXTV(PnPDevInfo, DEVICE_EVENT_PLUGGED);
            }
            else
#endif
            {
                if(num_of_partitions > 0)
                {
                    /* As of now only one media playback device partition is supported */
                    for( partition_index=0; partition_index < num_of_partitions; partition_index++)
                    {
                        partition_element = RetrieveFreePnPDeviceSlot();
                        if(NULL != partition_element)
                        {
                            ret_status = OSW_StoreGetPartitionInfo(device_name, partition_index, &partition_info);
                            if(OK == ret_status)
                            {
                                memset(partition_element->partiton_name,'\0',sizeof(partition_element->partiton_name));
                                if(device_name.length >= PARTITION_NAME_MAX_LENGTH)
                                {
                                    device_name.length = PARTITION_NAME_MAX_LENGTH -1;
                                }
                                (void)memcpy(partition_element->partiton_name, device_name.name, device_name.length);
                                memset(partition_element->device_mount_pathname,'\0',sizeof(partition_element->device_mount_pathname));
                                (void)memcpy(partition_element->device_mount_pathname, PNP_DEVICE_MOUNT_PATH_NAME, PNP_DEVICE_MOUNT_PATH_NAME_LEN);
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
                                 memset(partition_element->wk_device_mount_pathname,'\0',sizeof(partition_element->wk_device_mount_pathname));
                                (void)memcpy(partition_element->wk_device_mount_pathname, WK_PNP_DEVICE_MOUNT_PATH_NAME, PNP_DEVICE_MOUNT_PATH_NAME_LEN);
#endif
                                partition_element->partition_sub_type = partition_info.type;
                                partition_element->partition_length = device_name.length;
                                partition_element->partition_number = (partition_index + 1);
                                partition_element->num_of_partitions = num_of_partitions;
                                partition_element->partition_type = CoreRetrieveDevicePartitionType(partition_info.type);
                                partition_element->PnPDevInfo = PnPDevInfo;
                                partition_element->slot_used = true;
                                status = OK;
                                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","partiton_name = %s, partition_type = %x, partition_length = %d, partition_number = %d, num_of_partitions = %d",partition_element->partiton_name,partition_element->partition_type,partition_element->partition_length, partition_element->partition_number,partition_element->num_of_partitions));

                            }
                            else
                            {
                                /* Incase if the partition info fails, the device infomation is stored.
                                 * If the user selecst the device as Mediaplayback, since the partition info is not available, the device cannot be mounted.
                                 * In case the user selects the same for PVR functionality, the device information stored will be notified to XTV
                                 */
                                partition_element->partition_type = PNP_PARTITION_TYPE_NONE;
                                partition_element->PnPDevInfo = PnPDevInfo;
                                partition_element->slot_used = true;
                                status = OK;
                                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","partition_type = %x",partition_element->partition_type));
                            }
                        }
                    }
                }
                else
                {
                    partition_element = RetrieveFreePnPDeviceSlot();
                    if(NULL != partition_element)
                    {
                        partition_index = 0;
                        ret_status = OSW_StoreGetPartitionInfo(device_name, partition_index, &partition_info);
                        if(OK == ret_status)
                        {
                            memset(partition_element->partiton_name,'\0',sizeof(partition_element->partiton_name));
                            if(device_name.length >= PARTITION_NAME_MAX_LENGTH)
                            {
                                device_name.length = PARTITION_NAME_MAX_LENGTH -1;
                            }
                            (void)memcpy(partition_element->partiton_name, device_name.name, device_name.length);
                            memset(partition_element->device_mount_pathname,'\0',sizeof(partition_element->device_mount_pathname));
                            (void)memcpy(partition_element->device_mount_pathname, PNP_DEVICE_MOUNT_PATH_NAME, PNP_DEVICE_MOUNT_PATH_NAME_LEN);
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
                             memset(partition_element->wk_device_mount_pathname,'\0',sizeof(partition_element->wk_device_mount_pathname));
                            (void)memcpy(partition_element->wk_device_mount_pathname, WK_PNP_DEVICE_MOUNT_PATH_NAME, PNP_DEVICE_MOUNT_PATH_NAME_LEN);
#endif
                            partition_element->partition_sub_type = partition_info.type;
                            partition_element->partition_length = device_name.length;
                            partition_element->partition_number = (partition_index + 1);
                            partition_element->num_of_partitions = num_of_partitions;
                            partition_element->partition_type = CoreRetrieveDevicePartitionType(partition_info.type);
                            partition_element->PnPDevInfo = PnPDevInfo;
                            partition_element->slot_used = true;
                            status = OK;
                            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","partiton_name = %s, partition_type = %x, partition_length = %d, partition_number = %d, num_of_partitions = %d",partition_element->partiton_name,partition_element->partition_type,partition_element->partition_length, partition_element->partition_number,partition_element->num_of_partitions));
                        }
                        else
                        {
                            /* Incase if the partition info fails, the device infomation is stored.
                             * If the user selecst the device as Mediaplayback, since the partition info is not available, the device cannot be mounted.
                             * In case the user selects the same for PVR functionality, the device information stored will be notified to XTV
                             */
                            partition_element->partition_type = PNP_PARTITION_TYPE_NONE;
                            partition_element->PnPDevInfo = PnPDevInfo;
                            partition_element->slot_used = true;
                            status = OK;
                            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","partition_type = %x ret_status %d",partition_element->partition_type, ret_status));
                        }
                    }
                }
            }
            if (OK == status)
            {
                /* The device state is made as UPDATED, if the device is capabale and all the
                device information is completely updated.and ready to notify */
                SetPnPDeviceState(PnPDevInfo->device_no, PNP_DEVICE_STATE_UPDATED);

                if(pnp_dev_status != NULL)
                {
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","Notify APP now"));
#ifndef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
                    status = NotifyAPP(pnp_dev_status, DEVICE_EVENT_PLUGGED);
#endif
                }
                else
                {
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetPnpDeviceInfo","Notify APP later"));
                }
            }
            else
            {
                /* Need to make the device state as INITIALIZED, if the device is not capabale.*/
                SetPnPDeviceState(PnPDevInfo->device_no, PNP_DEVICE_STATE_INITIALIZED);
                /* Need to free the device slot, if the device is not capabale.*/
                PnPDevInfo->device_type = PNP_DEVICE_TYPE_ANY;
            }
        }
    }

    RESMGR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"CORESetPnpDeviceInfo","Exit"));
    return status;
}
#endif

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
/****************************************************************************
 *
 *  Function Name : COREIsDeviceXtvFS
 *
 *  Description   : Check if the device is XTVFS or Non-XTVFS by mounting the device
 *                  If mounting is success - device is XTVFS if not consider the same
 *                  as Non -XTVFS
 *
 *  param[in]      device name
 *                 partition name
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
static BOOLEAN COREIsDeviceXtvFS(UBYTE *dev_name, UBYTE* par_name)
{
    BOOLEAN ret_status = FALSE;
    XTVFSSTATUS xtvfs_status = XTVFS_ERROR;
    XSTATUS status = XSTATUS_OK;
    int hPBag;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","dev %s par %s", dev_name, par_name));
    status = XTVFS_CreatePpartInfoBag("B:",&hPBag);
    if ( status == XSTATUS_OK )
    {
        if(par_name != NULL)
        {
            status = XTVFS_BindInfoSetManageVolumeAsPartition(hPBag);
        }
        if ( status == XSTATUS_OK )
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","Partition is set"));
            xtvfs_status = XTVFS_Bind( dev_name, par_name,"B:", hPBag);
        }
        if(par_name != NULL)
        {
            if ( status == XSTATUS_OK )
            {
                status = XTVFS_DestroyPpartInfoBag(hPBag);
            }
        }

        if(XTVFS_SUCCEED == xtvfs_status)
        {
            xtvfs_status = XTVFS_Mount("B:");
            if(XTVFS_SUCCEED == xtvfs_status)
            {
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","MOUNT SUCCEEDED ------ DEVICE IS XTV"));

                xtvfs_status = XTVFS_UnMount("B:", 0);
                if(XTVFS_SUCCEED == xtvfs_status)
                {
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","UNMOUNT SUCCEEDED"));
                    xtvfs_status = XTVFS_UnBind("B:");
                    if(XTVFS_SUCCEED == xtvfs_status)
                    {
                        ret_status = TRUE;
                        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","UNBIND SUCCEEDED"));
                    }
                    else
                    {
                        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","UNBIND FAILED"));
                    }
                }
                else
                {
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","UNMOUNT FAILED"));
                }
            }
            else
            {
                xtvfs_status = XTVFS_UnBind("B:");
                if( xtvfs_status ==  XTVFS_SUCCEED)
                {
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","UNBIND SUCCEEDED ------AFTER MOUNT FAIL"));
                }
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","MOUNT FAILED ------ DEVICE IS NOT XTV"));
            }
        }
        else
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREIsDeviceXtvFS","BIND FAILED"));
        }
    }

    return ret_status;
}
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
/****************************************************************************
 *
 *  Function Name : CorePnPMountMediaPlaybackDevice
 *
 *  Description    Once the user selects the device to be used for media playback
 *                 functionality, the device should be mounted which is handled
 *                 in this function
 *
 *  param[in]      UBYTE    device_number
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
STATUS CorePnPMountMediaPlaybackDevice(UBYTE device_number)
{
    STATUS status = OK;
    ULONG  ret_status = 0;
    PNP_PARTITION_INFO *current_partition_info = NULL;
    char mount_name[PARTITION_NAME_MAX_LENGTH] = "\0";
    char *fstype;

    /* Retrieve the partition info for the device number */
    current_partition_info = RetrievePnPDeviceInfo(device_number);
    if(current_partition_info)
    {
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","part type 0x%X", current_partition_info->partition_sub_type ));
        switch( current_partition_info->partition_sub_type )
        {
            case PNP_PARTITION_SUB_TYPE_FAT16:
            case PNP_PARTITION_SUB_TYPE_FAT32_0B:
            case PNP_PARTITION_SUB_TYPE_FAT32_CB:
            case PNP_PARTITION_SUB_TYPE_FAT32_CC:
            case PNP_PARTITION_SUB_TYPE_FAT32_DB:
            case PNP_PARTITION_SUB_TYPE_FAT32_0C:
            case PNP_PARTITION_SUB_TYPE_FAT32_1B:
            case PNP_PARTITION_SUB_TYPE_FAT32_1C:
            case PNP_PARTITION_SUB_TYPE_FAT32_7C:
            case PNP_PARTITION_SUB_TYPE_FAT32_7D:
            case PNP_PARTITION_SUB_TYPE_FAT32_8B:
            case PNP_PARTITION_SUB_TYPE_FAT32_8C:
            case PNP_PARTITION_SUB_TYPE_FAT32_97:
            case PNP_PARTITION_SUB_TYPE_FAT32_98:
            {
                  fstype = (char *)DEVICE_FILE_SYSTEM_TYPE_VFAT;
            }
            break;

            case PNP_PARTITION_SUB_TYPE_LINUX:
            {
                fstype = (char *)DEVICE_FILE_SYSTEM_TYPE_EXT2;
            }
            break;

            case PNP_PARTITION_SUB_TYPE_LINUX_PLAIN_TEXT:
            {
                fstype = (char *)DEVICE_FILE_SYSTEM_TYPE_EXT3;
            }
            break;

            default:
            {
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","cannot mount FS %x Dev %s",current_partition_info->partition_sub_type,current_partition_info->partiton_name));
                RemoveDeviceInfoFromPartitionList( current_partition_info->PnPDevInfo->device_no );
                status = NOT_OK;
            }
            break;
        }

        if(OK == status)
        {
            sprintf(mount_name,"%s%d",current_partition_info->partiton_name,current_partition_info->partition_number);
            ret_status = mount(mount_name, current_partition_info->device_mount_pathname, fstype, OSW_STORAGE_MOUNT_READ_WRITE, NULL);
            if(ret_status)
            {
                status = NOT_OK;
                RemoveDeviceInfoFromPartitionList( current_partition_info->PnPDevInfo->device_no );
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","cannot mount FS %x Dev %s fstype %s",current_partition_info->partition_sub_type,mount_name,fstype));
            }
            else
            {
                status = OK;
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","MOUNTED FS %x Dev %s fstype %s",current_partition_info->partition_sub_type,mount_name,fstype));
            }
/*The below feature shall be defined in project defines.mk only when webkit jailing feature is enabled under multi process framework*/
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
                ret_status=mount(mount_name,current_partition_info->wk_device_mount_pathname,fstype,OSW_STORAGE_MOUNT_READ_WRITE,NULL);
               if(ret_status)
                {
                     status = NOT_OK;
                 RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","mounting of %s on %s failed!! errno %d",mount_name,current_partition_info->wk_device_mount_pathname,errno));

                }
             else
                {
                    status = OK;
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","MOUNTED FS %s Dev %s fstype %s",current_partition_info->wk_device_mount_pathname,mount_name,fstype));
                }
#endif
        }
    }
    else
    {
        status = NOT_OK;
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPMountMediaPlaybackDevice","Disk Not found for Mounting "));
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : CorePnPUnMountDevice
 *
 *  Description    Once the user selects the safe removal of the media playback device,
 *                the device is unmounted
 *
 *  param[in]      device_number - device number ofthe device to be un mounted
 *
 *  return        STATUS
 *                OK, NOT_OK
 *
 ******************************************************************************/
STATUS CorePnPUnMountDevice(UBYTE device_number)
{
    STATUS              status = OK;
    ULONG               ret_status = 0;
    PNP_PARTITION_INFO  *current_partition_info = NULL;
    void                *user_data = NULL;

    /* Retrieve the partition info for the mentioned device number */
    current_partition_info = RetrievePnPDeviceInfo(device_number);
    if(NULL != current_partition_info)
    {
        ret_status = umount(current_partition_info->device_mount_pathname);
        if(ret_status)
        {
            status |= NOT_OK;
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","cannot unmount FS %s", current_partition_info->device_mount_pathname));
        }
        else
        {
            status |= OK;
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","UN-MOUNTED FS %s", current_partition_info->device_mount_pathname));
        }
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
        ret_status = umount(current_partition_info->wk_device_mount_pathname);
        if(ret_status)
        {
            status |= NOT_OK;
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","CorePnPUnMountDevice CorePnPUnMountDevice cannot unmount FS %s", current_partition_info->wk_device_mount_pathname));
        }
        else
        {
            status |= OK;
           RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","CorePnPUnMountDevice CorePnPUnMountDevice UN-MOUNTED FS %s",current_partition_info->wk_device_mount_pathname));
        }
#endif
        if (status == OK)
        {
            if (OK == APIClearTimerCallback(f_umount_retry_timer_id))
            {
                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","clear retry timer"));
            }
            (void)RemoveDeviceInfoFromPartitionList(device_number);
        }
        else if (f_umount_retry_timer_id == API_TIMER_ID_INVALID)
        {
            if (NULL != (user_data = APIMalloc(sizeof(UBYTE))))
            {
                memcpy(user_data, &device_number, sizeof(UBYTE));
                if (OK == APISetTimerCallback(f_umount_retry_timer_delay, user_data, CoreUnmountRetryCallback, &f_umount_retry_timer_id))
                {
                    status = OK;            /*return OK  to caller on retry */
                    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","retry timer started"));
                }
                else
                {
                    status = NOT_OK;        /*return NOT OK  to caller as retry timer not started */
                    APIFree(user_data);
                    user_data = NULL;
                    (void)RemoveDeviceInfoFromPartitionList(device_number);
                }
            }
            else
            {
                status = NOT_OK;
                (void)RemoveDeviceInfoFromPartitionList(device_number);
            }
        }
        else
        {
            status = OK;
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","retry timer already started"));
        }
    }
    else
    {
        status = NOT_OK;
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CorePnPUnMountDevice","Disk Not found for Un Mounting "));
    }
    return status;
}

/**************************************************************************************
 *
 *  Function Name : CoreUnmountRetryCallback
 *
 *  Description    Retry timer callback
 *
 *  param[in]      ULONG timer_id, TAG user_data
 *
 *  return        void
 *
 ****************************************************************************************/
static void CoreUnmountRetryCallback(ULONG timer_id, TAG user_data)
{
    PNP_PARTITION_INFO  *current_partition_info = NULL;
    UBYTE               *device_number = (UBYTE *)user_data;

    current_partition_info = RetrievePnPDeviceInfo(*device_number);
    if(NULL != current_partition_info)
    {
        if(0 != umount(current_partition_info->device_mount_pathname))
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreUnmountRetryCallback","cannot unmount FS %s", current_partition_info->device_mount_pathname));
        }
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
        if ( 0 != umount(current_partition_info->wk_device_mount_pathname))
        {
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreUnmountRetryCallback","cannot unmount FS %s", current_partition_info->wk_device_mount_pathname));
        }
#endif
    }
    else
    {
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreUnmountRetryCallback","device not found in partition list "));
    }
    /*umount retry success/fail - free the device*/
    f_umount_retry_timer_id = API_TIMER_ID_INVALID;
    (void)RemoveDeviceInfoFromPartitionList(*device_number);
    APIFree(user_data);
    user_data = NULL;
}
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

#ifdef ENABLE_WIFI_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CORENotifyWifiEvent
 *  Description   : Wifi related event notification function.
 *                  This function will be called by SHIM to notify the below events
 *                  OSW_PNP_USB_WIFI_SCAN_COMPLETED,
 *                  OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED,
 *                  OSW_PNP_USB_WIFI_CONNECTION_DROPPED,
 *                  OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL,
 *                  OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,
 *                  OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED,
 *                  OSW_PNP_USB_WIFI_WPS_INVALID_PIN,
 *
 *  Parameters : wifi_event: Wifi events
 *               device_no : Device number
 *
 *  Returns : OSW_STATUS
 *          : OSW_OK or OSW_NOT_OK
 ******************************************************************************/
OSW_STATUS CORENotifyWifiEvent(OSW_PNP_USB_WIFI_DEV_EVENT wifi_event, UBYTE device_no)
{
    OSW_STATUS ret_status = OSW_NOT_OK;
    STATUS status = NOT_OK;
    PL_WIFI_EVENTS pnp_wifi_dev_status = {0};
    ULONG wifi_event_to_app = 0x0;
    WIFI_OPERATION_TYPE wifi_operation = WIFI_OPERATION_START_SCAN;
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
        "Wifi Event from SHIM: 0x%x ",wifi_event));
    do
    {
        /* Handler based on event notified */
        switch(wifi_event)
        {
            case OSW_PNP_USB_WIFI_SCAN_COMPLETED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_DEV_SCAN_COMPLETED;
                wifi_event_to_app                       = EV_WIFI_DEVICE_SCAN_STATUS;
                wifi_operation                          = WIFI_OPERATION_START_SCAN;
            }
            break;

            case OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED;
                wifi_event_to_app                       = EV_WIFI_AP_CONNECTION_STATUS;
                wifi_operation                          = WIFI_OPERATION_CONNECT;
                device_state                            = WIFI_DEV_STATE_CONNECTED_TO_AP;
            }
            break;

            case OSW_PNP_USB_WIFI_CONNECTION_DROPPED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_AP_CONNECT_DROPPED;
                wifi_event_to_app                       = EV_WIFI_AP_CONNECTION_STATUS;
                wifi_operation                          = WIFI_OPERATION_CONNECT;
                device_state                            = WIFI_DEV_STATE_DEV_AVAILABLE;
            }
            break;

            case OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_WPS_REGISTRATION_SUCCESS;
                wifi_event_to_app                       = EV_WIFI_WPS_REGISTRATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_START_WPS_REGISTRATION;
            }
            break;

            case OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_WPS_REGISTRATION_FAILED;
                wifi_event_to_app                       = EV_WIFI_WPS_REGISTRATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_START_WPS_REGISTRATION;
            }
            break;

            case OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_WPS_MULTIPLE_PBC_SESSIONS_DETECTED;
                wifi_event_to_app                       = EV_WIFI_WPS_REGISTRATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_START_WPS_REGISTRATION;
            }
            break;

            case OSW_PNP_USB_WIFI_WPS_INVALID_PIN:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_WPS_INVALID_PIN;
                wifi_event_to_app                       = EV_WIFI_WPS_REGISTRATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_START_WPS_REGISTRATION;
            }
            break;

#ifdef FEATURE_WIFI_AP_SUPPORT

	     case OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_AP_STA_ASSOCIATED;
                wifi_event_to_app                       = EV_WIFI_AP_STA_ASSOCIATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_AP_STA_ASSOCIATED;
            }
            break;

	      case OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED:
            {
                pnp_wifi_dev_status.event_description   = WIFI_EVENT_DESC_AP_STA_DISASSOCIATED;
                wifi_event_to_app                       = EV_WIFI_AP_STA_ASSOCIATION_STATUS;
                wifi_operation                          = WIFI_OPERATION_AP_STA_DISASSOCIATED;
            }
            break;
#endif

            default:
                break;
        }

       pnp_wifi_dev_status.device_number = device_no;

        status = WifiCheckTimerExpiry(wifi_operation);
        if(OK != status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
                     "WifiCheckTimerExpiry is failed: %d ",status));
        }

        WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
            "event[0x%x, %d] post to app",wifi_event_to_app,pnp_wifi_dev_status.event_description));

        status = OSQEasyPost(&pnp_wifi_dev_status,
            sizeof(PL_WIFI_EVENTS),
            APP_EV_QUEUE,
            OSGetTaskID(),
            APP_TASK,
            wifi_event_to_app);

        if(OK != status)
        {
            WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
                     "event post to app is failed: %d ",status));
        }

        if((OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED == wifi_event) ||
           (OSW_PNP_USB_WIFI_CONNECTION_DROPPED == wifi_event))
        {
            status = WiFiGetDeviceName(device_no, wifi_name);
            if(OK != status)
            {
                WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
                    "WiFiGetDeviceName Failed status : %d",status));
                break;
            }

            status = WifiSetDeviceState(wifi_name, device_state);

            if(OK != status)
            {
                RESMGR_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
                    "WifiSetDeviceState Failed status : %d",status));
                break;
            }
        }
    }
    while(FALSE);

    if(OK == status)
    {
        ret_status = OSW_OK;
    }
    else
    {
        ret_status = OSW_NOT_OK;
    }

    WIFI_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CORENotifyWifiEvent",
        "exit status = %d",ret_status));

    return ret_status;
}
#endif /* ENABLE_WIFI_SUPPORT */

/*CQ 966971: Hot plugin support for  ESATA device*/
/*******************************************************************************
 *
 *  Function Name : UpdateUSBDeviceAttachInfo
 *  Description : Updates the attached USB device information
 *
 *  Parameters : pnp_device_info: The device information structure given by the SHIM.
 *               PnPDevInfo: The device information structure given to application.
 *               pnp_dev_status: The device information structure given to application.
 *
 *  Returns : STATUS - NOT_OK/OK
 ******************************************************************************/
static STATUS UpdateUSBDeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status)
{
    UBYTE sysfs_path[MAX_USB_STR_LENGTH] = "0"; /* Assuming device number to be 0 */
    UBYTE product_name[MAX_USB_STR_LENGTH] = "UNKNOWN";
    /*making the port name generic*/
    UBYTE dev_port[MAX_USB_STR_LENGTH] = {0};
    UBYTE dev_num_str[MAX_DEV_NUM_STR_LENTH] = {0};
    ULONG name_length = 0;
    STATUS ret_status = OK;

    strncpy((char *)dev_port,"0-0.0.",MAX_USB_STR_LENGTH);

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo","ENTRY"));

    PnPDevInfo->device_type = GetCoreUSBDeviceType(pnp_device_info->bus.usb.usb_devtype);
    PnPDevInfo->device_info.usb_device_info.vendor_id = pnp_device_info->bus.usb.vendor_id;
    PnPDevInfo->device_info.usb_device_info.product_id = pnp_device_info->bus.usb.product_id;
    PnPDevInfo->device_info.usb_device_info.device_class = pnp_device_info->bus.usb.device_class;
    PnPDevInfo->device_info.usb_device_info.sub_class = pnp_device_info->bus.usb.sub_class;
    PnPDevInfo->device_info.usb_device_info.protocol = pnp_device_info->bus.usb.protocol;

    /* CQ772473 - Perform NULL checking wherever required. */
    if ((pnp_device_info->bus.usb.vendor_name != NULL )
        && (pnp_device_info->bus.usb.vendor_name_length > 0))
    {
        name_length = (pnp_device_info->bus.usb.vendor_name_length >= MAX_LENGTH_USB_VENDOR_NAME ) ? (MAX_LENGTH_USB_VENDOR_NAME - 1) : pnp_device_info->bus.usb.vendor_name_length;

        (void)memcpy(PnPDevInfo->device_info.usb_device_info.vendor_name,
                    pnp_device_info->bus.usb.vendor_name,
                    name_length);
    }

    PnPDevInfo->device_info.usb_device_info.vendor_name[name_length] = '\0';
    name_length = 0;

    /* CQ772473 */
    if ((pnp_device_info->bus.usb.serial_number != NULL )
        && (pnp_device_info->bus.usb.serial_number_length > 0))
    {
        name_length = (pnp_device_info->bus.usb.serial_number_length >= MAX_LENGTH_USB_SERIAL_NUMBER ) ? (MAX_LENGTH_USB_SERIAL_NUMBER - 1) : pnp_device_info->bus.usb.serial_number_length;

        (void)memcpy(PnPDevInfo->device_info.usb_device_info.serial_number,
                    pnp_device_info->bus.usb.serial_number,
                    name_length);
    }

    PnPDevInfo->device_info.usb_device_info.serial_number[name_length] = '\0';
    name_length = 0;

    /* CQ772473 */
    if ((pnp_device_info->bus.usb.device_name != NULL)
        && (pnp_device_info->bus.usb.device_name_length > 0))
    {
        name_length = ( pnp_device_info->bus.usb.device_name_length >= MAX_LENGTH_USB_DEVICE_NAME ) ? (MAX_LENGTH_USB_DEVICE_NAME - 1) : pnp_device_info->bus.usb.device_name_length;

        (void)memcpy(PnPDevInfo->device_info.usb_device_info.device_name,
                    pnp_device_info->bus.usb.device_name,
                    name_length);
    }

    PnPDevInfo->device_info.usb_device_info.device_name[name_length] = '\0';

    (void)memcpy(PnPDevInfo->device_info.usb_device_info.product_name,
                product_name,
                MAX_USB_STR_LENGTH);

    snprintf((char *)sysfs_path,MAX_USB_STR_LENGTH,"%d", PnPDevInfo->device_no);
    (void)memcpy(PnPDevInfo->device_info.usb_device_info.sysfs_path,
                sysfs_path,
                MAX_USB_STR_LENGTH);

    /* CQ 660546 - Box asserts when 2 HDDs are connected by cold/hot plug
               CORE has to notify the usb port to XTV by appending device no
               with usb port, like 0.0.0.0 , 0.0.0.1, 0.0.0.2, etc.. */

    /* convert the device num to string */
    snprintf((char *)dev_num_str,MAX_DEV_NUM_STR_LENTH, "%d", PnPDevInfo->device_no);
    /* append device number with  port */
    /*CQ 966971: Hot plugin support for  ESATA device*/
    strncat((char *)dev_port , (const char *)dev_num_str, MAX_DEV_NUM_STR_LENTH);

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo","after append usb_port %s", dev_port));

    (void)memcpy(PnPDevInfo->device_info.usb_device_info.usb_port,
                dev_port,
                MAX_USB_STR_LENGTH);

    PnPDevInfo->device_info.usb_device_info.bus_speed =
                                            (PNP_USB_BUS_SPEED)pnp_device_info->bus.usb.busSpeed;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo",
              "PnPDevInfo->device_type :%d", pnp_device_info->bus.usb.usb_devtype));
#ifdef ENABLE_WIFI_SUPPORT
    if(OSW_USB_DEV_TYPE_WIFI == pnp_device_info->bus.usb.usb_devtype)
    {
        do
        {
            ret_status = MHCMWIF_WifiGetDeviceCapability(
                           PnPDevInfo->device_info.usb_device_info.device_name,
                           &PnPDevInfo->device_info.usb_device_info.device_class_info.wifi.wifi_capabilities);
            /* ret_status = OK, for devices other than WIFI devices.*/
            if(OK != ret_status)
            {
                RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo",
                    "MHCMWIF_WifiGetDeviceCapability status = %d",ret_status));
                break;
            }
        }while(FALSE);
    }
    else if(OSW_USB_DEV_TYPE_MSD == pnp_device_info->bus.usb.usb_devtype)
#endif /*ENABLE_WIFI_SUPPORT*/
    {
        PnPDevInfo->device_info.usb_device_info.device_class_info.storage.power_state =
                                                pnp_device_info->bus.usb.dev.storage.powerState;
        PnPDevInfo->device_info.usb_device_info.device_class_info.storage.sector_count_high =
                                                pnp_device_info->bus.usb.dev.storage.sectorCount_high;
        PnPDevInfo->device_info.usb_device_info.device_class_info.storage.sector_count_low =
                                                pnp_device_info->bus.usb.dev.storage.sectorCount_low;
        PnPDevInfo->device_info.usb_device_info.device_class_info.storage.sector_size =
                                                pnp_device_info->bus.usb.dev.storage.sectorSize;
    }

#ifdef ENABLE_HID_SUPPORT
    if(OSW_USB_DEV_TYPE_HID == pnp_device_info->bus.usb.usb_devtype)
    {
        pnp_dev_status->device_info.usb_hid.device_class = PnPDevInfo->device_info.usb_device_info.device_class;
        pnp_dev_status->device_info.usb_hid.protocol = PnPDevInfo->device_info.usb_device_info.protocol;
        memcpy(pnp_dev_status->device_info.usb_hid.device_name, PnPDevInfo->device_info.usb_device_info.device_name,MAX_LENGTH_DEVICE_NAME);
    }
#endif /* ENABLE_HID_SUPPORT */

#ifdef ENABLE_USB_FRONTEND_SUPPORT
    if (PNP_DEVICE_TUNER == PnPDevInfo->device_type)
    {

        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_type = GetCoreUSBTunerType(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type);

        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.whitelisted =
                                                (pnp_device_info->bus.usb.bIsSupported == TRUE ? 1:0);


        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_mode =
                                                GetCoreUSBTunerMode(pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type,
                                                pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no);

        PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_no = pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no;

        pnp_dev_status->device_info.usb_tuner.usb_tuner_type =  PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_type;

        pnp_dev_status->device_info.usb_tuner.whitelisted =
                             PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.whitelisted;
        pnp_dev_status->device_info.usb_tuner.usb_tuner_mode =
                             PnPDevInfo->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_mode;
        pnp_dev_status->device_info.usb_tuner.usb_tuner_no =
                            pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no;

    }
#endif

    pnp_dev_status->bus_type = PnPDevInfo->bus_type;
    pnp_dev_status->device_type = PnPDevInfo->device_type;
    pnp_dev_status->action = DEVICE_ATTACH;
    pnp_dev_status->device_no = PnPDevInfo->device_no;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUSBDeviceAttachInfo","EXIT"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name   : UpdateRGMIIDeviceAttachInfo
 *  Description     : Updates the RGMII device information
 *
 *  Parameters      : pnp_device_info[IN]: The device information structure given by the SHIM.
 *                    PnPDevInfo    [OUT]: PnP Device information structure is updated.
 *                    pnp_dev_status[OUT]: PnP device status structure is updated.
 *
 *  Returns         : STATUS - NOT_OK/OK
 ******************************************************************************/

static STATUS UpdateRGMIIDeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status)
{
    STATUS ret_status = OK;
    ULONG device_name_length = 0;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRGMIIDeviceAttachInfo","ENTER"));

    PnPDevInfo->device_type = GetCoreRGMIIDeviceType(pnp_device_info->bus.rgmii_info.devtype);

    if ( (NULL != pnp_device_info->bus.rgmii_info.device_name ) &&
         (pnp_device_info->bus.rgmii_info.device_name_length > 0) )
    {
        device_name_length = (pnp_device_info->bus.rgmii_info.device_name_length >= MAX_LENGTH_RGMII_DEVICE_NAME) ? (MAX_LENGTH_RGMII_DEVICE_NAME - 1) : pnp_device_info->bus.rgmii_info.device_name_length;

        (void)memcpy(PnPDevInfo->device_info.rgmii_device_info.device_name,
                    pnp_device_info->bus.rgmii_info.device_name,
                    device_name_length);
    }

    PnPDevInfo->device_info.rgmii_device_info.device_name[device_name_length] = '\0';

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRGMIIDeviceAttachInfo",
                "device_type :%d device_name: %s", pnp_device_info->bus.rgmii_info.devtype,
                                                 pnp_device_info->bus.rgmii_info.device_name));

#ifdef ENABLE_WIFI_SUPPORT
    if(OSW_DEV_TYPE_WIFI == pnp_device_info->bus.rgmii_info.devtype)
    {
        ret_status = MHCMWIF_WifiGetDeviceCapability(
                       PnPDevInfo->device_info.rgmii_device_info.device_name,
                       &PnPDevInfo->device_info.rgmii_device_info.device_class_info.wifi.wifi_capabilities);

        /* ret_status = OK, for devices other than WIFI devices.*/
        if(OK != ret_status)
        {
            RESMGR_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRGMIIDeviceAttachInfo",
                "MHCMWIF_WifiGetDeviceCapability status = %d",ret_status));
        }
    }
#endif /*ENABLE_WIFI_SUPPORT*/


    pnp_dev_status->bus_type = PnPDevInfo->bus_type;
    pnp_dev_status->device_type = PnPDevInfo->device_type;
    pnp_dev_status->action = DEVICE_ATTACH;
    pnp_dev_status->device_no = PnPDevInfo->device_no;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRGMIIDeviceAttachInfo","EXIT"));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateESATADeviceAttachInfo
 *  Description : Updates the attached ESATA device information
 *
 *  Parameters : pnp_device_info: The device information structure given by the SHIM.
 *                          PnPDevInfo: The device information structure given to application.
 *                          pnp_dev_status: The device information structure given to application.
 *
 *  Returns : None
 ******************************************************************************/
static void UpdateESATADeviceAttachInfo(const OSW_PNP_DEV_INFO *pnp_device_info,PNP_DEVICE_INFO_EX *PnPDevInfo, PL_PNP_DEVICE_STATUS_EX *pnp_dev_status)
{
    UBYTE sysfs_path[MAX_USB_STR_LENGTH] = "0"; /* Assuming device number to be 0 */
    /*making the port name generic*/
    UBYTE dev_port[MAX_USB_STR_LENGTH] = {0};
    UBYTE dev_num_str[MAX_DEV_NUM_STR_LENTH] = {0};
    ULONG device_name_length = 0;

    strncpy((char *)dev_port,"0-0.0.",MAX_USB_STR_LENGTH);

    PnPDevInfo->bus_type = BUS_TYPE_ESATA;
    PnPDevInfo->device_type = PNP_DEVICE_MASS;

    (void)memcpy(PnPDevInfo->device_info.esata_device_info.model_number,
                pnp_device_info->bus.sata_info.model_number,
                MAX_LENGTH_ESATA_MODEL_ID);

	(void)memcpy(PnPDevInfo->device_info.esata_device_info.manufacturer,
                pnp_device_info->bus.sata_info.manufacturer,
                MAX_LENGTH_ESATA_MANUFACTURER_ID);
    /*CQ 993871*/
    (void)memcpy(PnPDevInfo->device_info.esata_device_info.firmware_revision_number,
                pnp_device_info->bus.sata_info.firmware_revision_number,
                MAX_LENGTH_FIRMWARE_REVISION_NUMBER);

    (void)memcpy(PnPDevInfo->device_info.esata_device_info.serial_number,
                pnp_device_info->bus.sata_info.serial_number,
                MAX_LENGTH_ESATA_SERIAL_NUMBER);

    if ((pnp_device_info->bus.sata_info.device_name != NULL)
        && (pnp_device_info->bus.sata_info.device_name_length > 0))
    {
        device_name_length = (pnp_device_info->bus.sata_info.device_name_length >= MAX_LENGTH_ESATA_DEVICE_NAME) ? (MAX_LENGTH_ESATA_DEVICE_NAME - 1) : pnp_device_info->bus.sata_info.device_name_length;

        (void)memcpy(PnPDevInfo->device_info.esata_device_info.device_name,
                    pnp_device_info->bus.sata_info.device_name,
                    device_name_length);
    }

    snprintf((char *)sysfs_path,MAX_USB_STR_LENGTH, "%d", PnPDevInfo->device_no);
    (void)memcpy(PnPDevInfo->device_info.esata_device_info.sysfs_path,
                sysfs_path,
                MAX_ESATA_STR_LENGTH);

    /* CQ 660546 - Box asserts when 2 HDDs are connected by cold/hot plug
                   CORE has to notify the usb port to XTV by appending device no
                   with usb port, like 0.0.0.0 , 0.0.0.1, 0.0.0.2, etc.. */

    /* convert the device num to string */
    snprintf((char *)dev_num_str,MAX_DEV_NUM_STR_LENTH, "%d", PnPDevInfo->device_no)  ;
    /* append device number with  port */
    strncat((char *)dev_port , (const char *)dev_num_str, MAX_DEV_NUM_STR_LENTH);

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","after append esata_port %s", dev_port));

    (void)memcpy(PnPDevInfo->device_info.esata_device_info.esata_port,
                dev_port,
                MAX_ESATA_STR_LENGTH);
    /*CQ 993871*/
    PnPDevInfo->device_info.esata_device_info.features = pnp_device_info->bus.sata_info.features;

    PnPDevInfo->device_info.esata_device_info.device_name_length=
                                            pnp_device_info->bus.sata_info.device_name_length;

    PnPDevInfo->device_info.esata_device_info.device_class_info.storage.sector_count_high =
                                            pnp_device_info->bus.sata_info.dev.storage.sectorCount_high;

    PnPDevInfo->device_info.esata_device_info.device_class_info.storage.sector_count_low =
                                            pnp_device_info->bus.sata_info.dev.storage.sectorCount_low;

    PnPDevInfo->device_info.esata_device_info.device_class_info.storage.sector_size =
                                            pnp_device_info->bus.sata_info.dev.storage.sectorSize;

    PnPDevInfo->device_info.esata_device_info.device_class_info.storage.power_state =
                                            pnp_device_info->bus.sata_info.dev.storage.powerState;

    pnp_dev_status->bus_type = BUS_TYPE_ESATA;
    pnp_dev_status->device_type = PnPDevInfo->device_type;
    pnp_dev_status->action = DEVICE_ATTACH;
    pnp_dev_status->device_no = PnPDevInfo->device_no;

}

/*******************************************************************************
 *
 *  Function Name : ResetPnPDeviceInfo
 *  Description   : Initialises the PNP Device info slots to default.
 *  Parameters    :
 *
 *  Returns       : None.
 *                  None.
 ******************************************************************************/
static void ResetPnPDeviceInfo(void)
{
    UBYTE device_count = 0;

    for( device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count )
    {
        gpnp_device_info[device_count].bus_type = BUS_TYPE_ANY;
        f_pnp_device_state[device_count] = PNP_DEVICE_STATE_INITIALIZED;
#if defined (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
        g_xtv_pnp_device_info[device_count].used = FALSE;
#endif/*ENABLE_USB_XTVLITE_SUPPORT*/
    }
}


/*******************************************************************************
 *
 *  Function Name : ClearPnPDevices
 *  Description   : Clears the PNP Device info if any.
 *  Parameters    :
 *
 *  Returns       : None.
 *                  None.
 ******************************************************************************/
void ClearPnPDevices(void)
{
	ResetPnPDeviceInfo();
}


/*******************************************************************************
 *
 *  Function Name : GetPnPDeviceSlotToUpdate
 *  Description   : Gets the memory slot for the device information to be stored.
 *
 *  Parameters    : pnp_dev_info: pointer to the variable address where the slot
 *                                  address needs to be written
 *                  device_no: device number allocated by the SHIM
 *                  clearFlag: This Flag is set when the device detach is done
 *
 *  Returns       : OK: the slot is available.
 *                  NOT_OK: if there is a memory problem.
 ******************************************************************************/

STATUS GetPnPDeviceSlotToUpdate(PNP_DEVICE_INFO_EX **pnp_dev_info, int device_no, BOOLEAN clearFlag)
{
    UBYTE device_count = 0;
    STATUS status = NOT_OK;
    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPnPDeviceSlotToUpdate","ENTRY"));

    if ( gPnPInitialized == 0 )
    {
        ResetPnPDeviceInfo();
        gPnPInitialized = 1;
    }

    for( device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count )
    {
        /* ULive01938732: STB reboots during Safe removal of HDD after Hotplugin
         *  Adding a condition check to return the pnp device info based on device no.
         */
        if ((clearFlag == TRUE) && (gpnp_device_info[device_count].device_no == device_no))
        {
            *pnp_dev_info = &gpnp_device_info[device_count];
            status = OK;
            break;
        }

        else if((gpnp_device_info[device_count].bus_type == BUS_TYPE_ANY) && (clearFlag == FALSE))
        {
            *pnp_dev_info = &gpnp_device_info[device_count];
            status = OK;
            break;
        }
    }

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPnPDeviceSlotToUpdate","EXIT","STATUS : %d\n",status));

    return status;
}
#endif /*ENABLE_USB_XTVLITE_SUPPORT || ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT || ENABLE_USB_FRONTEND_SUPPORT */

#if (defined (CDI) && defined (IP_STACK_USED))
/*******************************************************************************
 *
 *  Function Name : CORENotifyNetworkDeviceStatus
 *  Description   : callback function called by SHIM to inform
                    the carrier state of the pnp network device .
 *
 *  Parameters    : oswStatus - nw device carrier status
 *
 *  Returns       : OSW_OK/OSW_NOT_OK
 ******************************************************************************/
OSW_STATUS CORENotifyNetworkDeviceStatus(OSW_NETWORK_DEVICE_STATUS *oswStatus)
{
    OSW_STATUS status = OSW_NOT_OK;
    IP_PL_NW_DEV_CARRIER_STATUS pl_nw_dev_carrier_status;
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    UBYTE bridge_name[MAX_IFACE_NAME_LENGTH] = {0};
#endif

    do
    {
        memset((void *)&pl_nw_dev_carrier_status, 0, sizeof(IP_PL_NW_DEV_CARRIER_STATUS));

        /* CQ772473 */
        if (NULL == oswStatus)
        {
            CORE_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "CORENotifyNetworkDeviceStatus",
                              "Input param is NULL"));
            break;
        }
        if((MAX_IFACE_NAME_LENGTH - 1) < strlen(oswStatus->interfaceName))
        {

            CORE_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "CORENotifyNetworkDeviceStatus",
                              "Interface name exceeds MAX_IFACE_NAME_LENGTH(6) \n"));

            break;
        }

        memcpy((void *)pl_nw_dev_carrier_status.iface_name,
                    (void *)oswStatus->interfaceName,
                    MAX_IFACE_NAME_LENGTH);

        pl_nw_dev_carrier_status.carrier_status = (NW_DEVICE_CARRIER_STATUS)oswStatus->carrierStatus;

        CORE_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "CORENotifyNetworkDeviceStatus",
                          "carrier_status = %d interface_name: %s \n",
                          oswStatus->carrierStatus, oswStatus->interfaceName));

#ifdef ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI
        if(0 == strncmp((char *)f_usb_eth_dev_name, oswStatus->interfaceName, MAX_IFACE_NAME_LENGTH))
        {
            if(OS_NO_ERR == OSQEasyPost(&pl_nw_dev_carrier_status,
                                                         sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                                                         HTT_EV_QUEUE,
                                                         OSGetTaskID(),
                                                         HTT_TASK,
                                                         IP_EV_PNP_DEVICE_CARRIER_STATUS))
            {
                status = OSW_OK;
            }
        }
        else
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */
        {
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        if(strcmp(oswStatus->interfaceName, NETWORK_BRIDGE_NAME) != 0)
        {
            if(OS_NO_ERR == OSQEasyPost(&pl_nw_dev_carrier_status,
                                        sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                                        HMC_NWMGR_EV_QUEUE,
                                        OSGetTaskID(),
                                        HMC_NWMGR_TASK,
                                        HMC_NWMGR_MSG_CARRIER_STATUS))
            {
                status = OSW_OK;
            }
        }
        else
#endif

        {
            if(OS_NO_ERR == OSQEasyPost(&pl_nw_dev_carrier_status,
                                                sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                                                IP_EV_QUEUE,
                                                OSGetTaskID(),
                                                IP_TASK,
                                                IP_EV_NW_DEVICE_CARRIER_STATUS))
            {
                status = OSW_OK;
            }
        }

        }
    }while(FALSE);

    return status;

}

#endif /* (CDI) & (IP_STACK_USED)*/
/*******************************************************************************
 *
 *  Function Name : CoreGetPnPDeviceInfoEx
 *  Description   : Core Internal function to retrive the PnP device Information.
 *
 *  Parameters    : pnp_dev_info: pointer to the structure where the retrived device
 *                  information needs to be saved.
 *                  num_of_device: in/out parameter where the input paramter contains
 *                  the number of  devices it needs information about. out paramter contains
 *                  the actual number of devices the information retrieved.
 *
 *  Returns       : OK: the slot is available.
 *                  NOT_OK: if there is a memory problem.
 ******************************************************************************/

STATUS CoreGetPnPDeviceInfo(PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    USHORT run = 0,count = 0;
    PNP_DEVICE_STATE dev_state = PNP_DEVICE_STATE_NONE;

    for (run = 0; (run < MAX_NUMBER_OF_PNPDEVICES) && (count < (*num_of_device)) ; run++)
    {
        if ((gpnp_device_info[run].bus_type != BUS_TYPE_ANY) &&
            ((bus_type == gpnp_device_info[run].bus_type) || (bus_type == BUS_TYPE_ANY)))
        {
            GetPnPDeviceState(gpnp_device_info[run].device_no, &dev_state);
            if (((device_type == PNP_DEVICE_TYPE_ANY)||
                (device_type == gpnp_device_info[run].device_type)) &&
                ((dev_state == PNP_DEVICE_STATE_UPDATED) || (dev_state == PNP_DEVICE_STATE_NOTIFIED_APP)))
            {
                (void)memcpy(&pnp_dev_info[count], &(gpnp_device_info[run]), sizeof(PNP_DEVICE_INFO_EX));
                count++;
            }
        }
    }
    *num_of_device=count;

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CoreGetPnPDeviceInfoByName
 *  Description   : Core Internal function to retrive the PnP device Information
 *                  based on the device name.
 *
 *  Parameters    : [in] device_name - pnp device name
 *                  [out] pnp_dev_info - pnp device information
 *
 *  Returns       : OK - on success
 *                  NOT_OK - on failure
 ******************************************************************************/
STATUS CoreGetPnPDeviceInfoByName(UBYTE *device_name, PNP_DEVICE_INFO_EX *pnp_dev_info)
{
    STATUS status = NOT_OK;
    USHORT run = 0;

    RESMGR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "CoreGetPnPDeviceInfoByName","device_name = %s", device_name));

    if (device_name && pnp_dev_info)
    {
        for (run = 0; run < MAX_NUMBER_OF_PNPDEVICES ; run++)
        {
            if(0 == (strncmp((char *)device_name, (const char *)gpnp_device_info[run].device_info.usb_device_info.device_name, MAX_LENGTH_DEVICE_NAME)))
            {
                (void)memcpy(pnp_dev_info, &(gpnp_device_info[run]), sizeof(PNP_DEVICE_INFO_EX));
                status = OK;

            /* ULive02073463 -Break the loop when  the device name matches  */
            break;
            }
        }
    }

    RESMGR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "CoreGetPnPDeviceInfoByName","status = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CoreGetPnPDeviceInfoByVendorAndProductId
 *  Description   : Core Internal function to retrive the PnP device Information
 *                  based on vendor id and product id
 *
 *  Parameters    : [in] vendor_id     - vendor id of required device
 *                  [in] product_id    - product id of required device
 *                  [out] pnp_dev_info - required pnp device info
 *
 *  Returns       : OK: the slot is available.
 *                  NOT_OK: if there is a memory problem.
 ******************************************************************************/
STATUS CoreGetPnPDeviceInfoByVendorAndProductId(ULONG vendor_id, ULONG product_id,
                                                PNP_DEVICE_INFO_EX *pnp_dev_info)
{
    STATUS status = NOT_OK;
    UBYTE run = 0;

    RESMGR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CoreGetPnPDeviceInfoByVendorAndProductId",
                "[vendor_id,product_id] = [0x%x,0x%x]", vendor_id, product_id));

    /* NULL check for *pnp_dev_info is not added as this call comes from Core */

    for(run = 0; run < MAX_NUMBER_OF_PNPDEVICES; run++)
    {
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CoreGetPnPDeviceInfoByVendorAndProductId",
                    "[run = %d][vendor_id,product_id] = [0x%x,0x%x] bus_type = %d",
                    run, gpnp_device_info[run].device_info.usb_device_info.vendor_id,
                    gpnp_device_info[run].device_info.usb_device_info.product_id,
                    gpnp_device_info[run].bus_type));

        if ((gpnp_device_info[run].bus_type != BUS_TYPE_ANY) &&
            (vendor_id == gpnp_device_info[run].device_info.usb_device_info.vendor_id) &&
            (product_id == gpnp_device_info[run].device_info.usb_device_info.product_id))
        {
            memcpy(pnp_dev_info, &gpnp_device_info[run], sizeof(PNP_DEVICE_INFO_EX));
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORETsBufferLowThresholdReachedXt
 *  Description   : Driver will inform Core when the lower threshold set by Core
 *                  has been reached. Core will notify the App task
 *
 *  Parameters    : front_end: The front end type.
 *                  device_no: The device number corresponding to the front-end.
 *                  buffer_level: Buffer level that has been reached.
 *
 *  Returns       : OK: Success
 *                  NOT_OK: Failure.
 ******************************************************************************/

HDI_STATUS CORETsBufferLowThresholdReachedXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG buffer_level)
{
    OS_STATUS ret_status = NOT_OK;
    PL_TSBUFFER_LOW_THRESHOLD_REACHED low_payload;

    front_end = front_end;    /*To avoid Lint warning 715*/

    ret_status = XCCheckTunerUsed(device_no, &(low_payload.xconnection));
    if (ret_status == OK)
    {

        low_payload.buffer_level = buffer_level;

        ret_status = OSQEasyPost((void *)&low_payload, sizeof(PL_TSBUFFER_LOW_THRESHOLD_REACHED),
                        APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_TSBUFFER_LOW_THRESHOLD_REACHED);
        if (ret_status != OK)
        {
            ret_status = NOT_OK;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CORETsBufferHighThresholdReachedXt
 *  Description   : Driver will inform Core when the high threshold set by Core
 *                  has been reached. Core will notify the App task
 *
 *  Parameters    : front_end: The front end type.
 *                  device_no: The device number corresponding to the front-end.
 *                  buffer_level: Buffer level that has been reached.
 *
 *  Returns       : OK: Success
 *                  NOT_OK: Failure.
 ******************************************************************************/

HDI_STATUS CORETsBufferHighThresholdReachedXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG buffer_level)
{
    OS_STATUS ret_status = NOT_OK;
    PL_TSBUFFER_HIGH_THRESHOLD_REACHED high_payload;

    front_end = front_end;    /*To avoid Lint warning 715*/

    ret_status = XCCheckTunerUsed(device_no, &(high_payload.xconnection));
    if (ret_status == OK)
    {
        high_payload.buffer_level = buffer_level;

        ret_status = OSQEasyPost((void *)&high_payload, sizeof(PL_TSBUFFER_HIGH_THRESHOLD_REACHED),
                        APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_TSBUFFER_HIGH_THRESHOLD_REACHED);
        if (ret_status != OK)
        {
            ret_status = NOT_OK;
        }
    }

    return ret_status;
}

#ifdef HDTV
/*******************************************************************************
 *
 *  Function Name : GetHDMIDiags
 *  Description   : Passes the hdmi and hdcp version information from SHIM to
 *                  the diagnostic function
 *
 *  Parameters    : HDMI_DIAGS: structure to store the diagnostics
 *
 *  Returns       : OK: Success
 *                  NOT_OK: Failure.
 ******************************************************************************/

STATUS GetHDMIDiags(HDMI_DIAGS *diags)
{
    ULONG num_of_devices,loop_index;
    HDI_DEVICE_CAPABILITY dev_caps[HDMI_MAX_NUMBER_OF_PORTS];
    STATUS ret_status = OK;

    if (HDIGetNumberOfDevices(HDI_DEVICE_HDMI, &num_of_devices) != OK)
    {
        ret_status = NOT_OK;
    }
    else
    {
        for( loop_index = 0; loop_index < num_of_devices; loop_index++)
        {
            if(HDIGetDeviceCapability(HDI_DEVICE_HDMI,loop_index,&dev_caps[loop_index]) != OK)
            {
                ret_status = NOT_OK;
            }
            else
            {
                diags->hdmi_info[loop_index].hdmi_version_major = dev_caps[loop_index].device_info.hdmi_info_v1.hdmi_version_major;
                diags->hdmi_info[loop_index].hdmi_version_minor = dev_caps[loop_index].device_info.hdmi_info_v1.hdmi_version_minor;
                diags->hdmi_info[loop_index].hdmi_version_revision = dev_caps[loop_index].device_info.hdmi_info_v1.hdmi_version_revision;
                diags->hdmi_info[loop_index].reserved1 = dev_caps[loop_index].device_info.hdmi_info_v1.reserved1;
                diags->hdmi_info[loop_index].hdcp_version_major = dev_caps[loop_index].device_info.hdmi_info_v1.hdcp_version_major;
                diags->hdmi_info[loop_index].hdcp_version_minor = dev_caps[loop_index].device_info.hdmi_info_v1.hdcp_version_minor;
                diags->hdmi_info[loop_index].hdcp_version_revision = dev_caps[loop_index].device_info.hdmi_info_v1.hdcp_version_revision;
                diags->hdmi_info[loop_index].reserved2 = dev_caps[loop_index].device_info.hdmi_info_v1.reserved2;
            }
        }

        diags->number_of_ports_present = num_of_devices;
    }
    return ret_status;

}

#ifdef ENABLE_HDMI_CEC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetHDMICECDiags
 *  Description   : Gets HDMI CEC diagnostics from SHIM layer.
 *
 *  Parameters    : HDMI_CEC_DIAGS: structure to store diagnostics
 *
 *  Returns       : OK: Success
 *                  NOT_OK: Failure.
 ******************************************************************************/
STATUS GetHDMICECDiags(HDMI_CEC_DIAGS *diags)
{
    HDMI_CEC_DIAG_INFO shim_cec_diags = {0};
    STATUS ret_status = NOT_OK;
    STATUS shim_status = NOT_OK;
    if (diags != NULL)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetHDMICECDiags",
            "Getting HDMI CEC diagnostics from SHIM"));
        shim_status = HDISHIM_GetHDMICecDiagInfo(&shim_cec_diags);
        if (shim_status == OK)
        {
            diags->cec_opcode = shim_cec_diags.cec_opcode;
            diags->cec_write_error_status =
                shim_cec_diags.cec_write_error_status;
            ret_status = OK;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetHDMICECDiags",
                "CEC opcode=0x%lx write_error_status=0x%lx",
                (unsigned long)diags->cec_opcode,
                (unsigned long)diags->cec_write_error_status));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetHDMICECDiags",
                "HDISHIM_GetHDMICecDiagInfo returned error: %d", shim_status));
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetHDMICECDiags",
            "NULL diags pointer passed"));
    }

    return ret_status;
}
#endif /* ENABLE_HDMI_CEC_SUPPORT */
#endif /*HDTV*/

#ifdef BISS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CORE_SetEncryptionMode
 *  Description   : Core Internal function to retrive demux number associated with
 *                  xconnection and inform the driver about the same
 *
 *  Parameters    : xconn: xconnection
 *
 *  Returns       : OK: If the HDI function returns OK
 *                  NOT_OK: If the HDI function has a problem
 ******************************************************************************/
USHORT CORE_SetEncryptionMode(ULONG connection)
{
    ULONG device_no;

    STATUS status;

    device_no = GetDemuxDeviceNum(connection);

    status = HDISetEncryptionMode( device_no, BISS_ENCRYPTION);

    return status;
}
#endif /* BISS_SUPPORT */

/*******************************************************************************
 *
 * Function Name : GetNumOfDevices
 * Description   : This function returns the number of devices supported for
 *                 the mentioned device type.
 *
 * Parameters    : device_name (IN): Device Type
 *                 p_num_devices (OUT): Instances of the device
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Device Name
 ******************************************************************************/
STATUS GetNumOfDevices (DEVICE_NAME device_name, DEVICE_NO *p_num_devices)
{
    STATUS status = OK;
    HDI_STATUS hdi_status;

    hdi_status = HDIGetNumberOfDevices((HDI_DEVICE_NAME)device_name, p_num_devices);
    status = ConvertHDIAPIStatus(STAT_DRIVE, hdi_status);

    return status;
}

/*******************************************************************************
 *
 * Function Name : ConvertCoreToHdiDeviceName
 * Description   : This function returns the hdi device name
 *
 * Parameters    : device_name, hdi_device_name
 * Changes       : None
 * Returns       : status
 ******************************************************************************/
STATUS ConvertCoreToHdiDeviceName(DEVICE_NAME device_name, HDI_DEVICE_NAME *hdi_device_name)
{
    STATUS status = OK;

    switch(device_name)
    {
        case DEVICE_HDMI:
        *hdi_device_name = HDI_DEVICE_HDMI;
        break;

        case DEVICE_TEXTDISPLAY:
        *hdi_device_name = HDI_DEVICE_TEXT_DISPLAY;
        break;

        case DEVICE_POWER:
        *hdi_device_name = HDI_DEVICE_POWER;
        break;

        default:
        status = NOT_OK;
        break;
    }
    return status;
}

/* ULive01263677 */
/*******************************************************************************
 *
 *  Function Name : CopyDeviceHDMI_V1
 *  Description   : Converts data type from HDMI_INFO_V1 to HDMI_INFO
 *
 *  Parameters    : pSrc - Input , pDest - Output
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
static void CopyDeviceHDMI_V1( HDMI_INFO_V1 *pSrc, HDMI_INFO *pDest )
{
    if ( pSrc && pDest )
    {
        pDest->hdmi_version_major =  pSrc->hdmi_version_major;
        pDest->hdmi_version_minor = pSrc->hdmi_version_minor;
        pDest->hdmi_version_revision = pSrc->hdmi_version_revision;
        pDest->hdcp_version_major = pSrc->hdmi_version_major;
        pDest->hdcp_version_minor = pSrc->hdcp_version_minor;
        pDest->hdcp_version_revision = pSrc->hdcp_version_revision;
    }

}

/*******************************************************************************
 *
 *  Function Name : CopyDeviceTextDisplay_V1
 *  Description   : Converts data type from TEXT_DISPLAY_INFO_V1 to TEXT_INFO
 *
 *  Parameters    : pSrc - Input , pDest - Output
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
static void CopyDeviceTextDisplay_V1( TEXT_DISPLAY_INFO_V1 *pSrc, TEXT_INFO *pDest )
{
    if ( pSrc && pDest )
    {
        pDest->supported_charset = pSrc->supported_charset;
        pDest->num_of_rows = pSrc->number_of_rows;
        pDest->num_units_in_row = pSrc->number_of_units_in_row;

    }

}

/*******************************************************************************
 *
 *  Function Name : CopyDevicePower_V1
 *  Description   : Converts data type from POWER_DEVICE_INFO_V1 to POWER_DEVICE_INFO
 *
 *  Parameters    : pSrc - Input , pDest - Output
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
static void CopyDevicePower_V1( POWER_DEVICE_INFO_V1 *pSrc, POWER_DEVICE_INFO *pDest )
{
    if ( pSrc && pDest )
    {
        pDest->low_power_standby_supported = pSrc->low_power_standby_supported;
        pDest->wakeup_sources = pSrc->wakeup_sources;
        pDest->max_alarm_duration = pSrc->max_alarm_duration;
    }
}

/*******************************************************************************
 *
 * Function Name : GetDeviceCapability
 * Description   : This function returns the device capability for the given
 *                 device type and device instance.
 *
 * Parameters    : device_name (IN): Device Type
 *                 device_no (IN): Instances of the device
 *                 p_capability (OUT): Device specific information
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Device Name / Device No
 ******************************************************************************/
STATUS GetDeviceCapability (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability)
{
    STATUS status = OK;
    HDI_STATUS hdi_status = OK;
    HDI_DEVICE_NAME hdi_device_name;
    HDI_DEVICE_CAPABILITY hdi_device_capability;

    status = ConvertCoreToHdiDeviceName(device_name, &hdi_device_name);
    if(status == OK)
    {
        hdi_status = HDIGetDeviceCapability(hdi_device_name, device_no, &hdi_device_capability );

        if (OK == hdi_status)
        {
            /* Manual type conversion */
            p_capability->version = hdi_device_capability.version;
            /* ULive01263677 */
            switch (device_name)
                {
                    case DEVICE_HDMI:
                        CopyDeviceHDMI_V1( &hdi_device_capability.device_info.hdmi_info_v1,
                            &p_capability->device_info.hdmi_info );
                    break;
                    case DEVICE_TEXTDISPLAY:
                        CopyDeviceTextDisplay_V1( &hdi_device_capability.device_info.text_display_info_v1,
                            &p_capability->device_info.text_info );
                    break;
                    case DEVICE_POWER:
                        CopyDevicePower_V1( &hdi_device_capability.device_info.power_device_info_v1,
                            &p_capability->device_info.power_info );
                    break;
                    default:
                        status = ILLEGAL_PARAMETER;
                    break;
                }
        }

        status = ConvertHDIAPIStatus(STAT_DRIVE, hdi_status);
    }
    return status;

}

/*******************************************************************************
 *
 * Function Name : DisplayFrontPanelText
 * Description   : This function is used display some text on the Front panel
 *                 Text Display device
 *
 * Parameters    : device_no (IN): Instances of the device
 *                 p_fptext (IN): Text Information
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Parameters
 ******************************************************************************/
STATUS DisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext)
{
    STATUS status = OK;
    HDI_STATUS hdi_status;

    hdi_status = HDIDisplayFrontPanelText(device_no, (FP_TEXT *)p_fptext);
    status = ConvertHDIAPIStatus(STAT_DRIVE, hdi_status);

    return status;
}

/*******************************************************************************
 *
 * Function Name : ClearFrontPanelText
 * Description   : This function is used to clear the entire display on the
 *                 Front panel Text Display device
 *
 * Parameters    : device_no (IN): Instances of the device
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Parameters
 ******************************************************************************/
STATUS ClearFrontPanelText (DEVICE_NO device_no)
{
    STATUS status = OK;
    HDI_STATUS hdi_status;

    hdi_status = HDIClearFrontPanelText(device_no);
    status = ConvertHDIAPIStatus(STAT_DRIVE, hdi_status);

    return status;
}

#ifdef ENABLE_TEVEL_SENSOR
/*******************************************************************************
 *
 * Function Name : NotifyMWClient
 * Description   : This function is used for usb device notification to NotifyMWClient along
 *
 * Parameters    : PL_PNP_DEVICE_STATUS_EX (IN): pnp device info
 *                 HDI_PNP_DEVICE_EVENT (IN): plugged and unplugged events.
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
static STATUS NotifyMWClient(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status, HDI_PNP_DEVICE_EVENT event)
{
    MW_CLIENT_PL_USB_DEVICE_STATUS pl_usb_dev_status;
    STATUS status = NOT_OK;

    if (BUS_TYPE_USB == pnp_dev_status->bus_type)
    {
        if(DEVICE_EVENT_PLUGGED == event)
        {
            pl_usb_dev_status.usb_dev_status = USB_DEVICE_ATTACHED;
        }
        else
        {
            pl_usb_dev_status.usb_dev_status = USB_DEVICE_DETACHED;
        }

        status = OSQEasyPost(&pl_usb_dev_status, sizeof(MW_CLIENT_PL_USB_DEVICE_STATUS), MW_CLIENT_EV_QUEUE,
                           OSGetTaskID(), MW_CLIENT_TASK, MW_CLIENT_EV_USB_STATUS);

        AP_MWC_DBG((MW_LOG_DEBUG,INS_FILE_LINE, "For Func8/Func9", "posted event=0x%X to MWC status=%d \n",MW_CLIENT_EV_USB_STATUS,pl_usb_dev_status.usb_dev_status));
    }

    return(status);
}
#endif /* ENABLE_TEVEL_SENSOR */
/*******************************************************************************
 *
 * Function Name : NotifyAPP
 * Description   : This function is used for usb device notification to APP along
 *                  with device information and event on App init.
 *
 * Parameters    : PL_PNP_DEVICE_STATUS_EX (IN): pnp device info
 *                 HDI_PNP_DEVICE_EVENT (IN): plugged and unplugged events.
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
STATUS NotifyAPP(PL_PNP_DEVICE_STATUS_EX *pnp_dev_status, HDI_PNP_DEVICE_EVENT event)
{
    PL_PNP_DEVICE_STATUS_EX pnp_dev_notification;
    STATUS status = NOT_OK;
    ULONG event_type = EV_PNP_DEVICE_DETACH;
    PNP_DEVICE_STATE dev_state = 0;

    RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyAPP",
        "f_post_pnp_event_to_app %ld event %d", f_post_pnp_event_to_app, event));
    GetPnPDeviceState(pnp_dev_status->device_no, &dev_state);

    /* Start notifying events only after  */
    if ((PNP_DEVICE_STATE_UPDATED == dev_state) && (f_post_pnp_event_to_app == TRUE))
    {
        f_last_plug_event_posted_to_app = TRUE;

        if(DEVICE_EVENT_PLUGGED == event)
        {
            event_type = EV_PNP_DEVICE_ATTACH;
        }
        else
        {
            event_type = EV_PNP_DEVICE_DETACH;
        }

        pnp_dev_notification.bus_type = pnp_dev_status->bus_type;
        pnp_dev_notification.device_type = pnp_dev_status->device_type;
        pnp_dev_notification.action = pnp_dev_status->action;
        pnp_dev_notification.device_no = pnp_dev_status->device_no;

#ifdef ENABLE_USB_FRONTEND_SUPPORT
        if(PNP_DEVICE_TUNER == pnp_dev_status->device_type )
        {
            pnp_dev_notification.device_info.usb_tuner.usb_tuner_type = pnp_dev_status->device_info.usb_tuner.usb_tuner_type;
            pnp_dev_notification.device_info.usb_tuner.whitelisted = pnp_dev_status->device_info.usb_tuner.whitelisted;
            pnp_dev_notification.device_info.usb_tuner.usb_tuner_mode = pnp_dev_status->device_info.usb_tuner.usb_tuner_mode;
            pnp_dev_notification.device_info.usb_tuner.usb_tuner_no = pnp_dev_status->device_info.usb_tuner.usb_tuner_no;
        }
#endif /*ENABLE_USB_FRONTEND_SUPPORT*/

#ifdef ENABLE_HID_SUPPORT
        if(PNP_DEVICE_HID == pnp_dev_status->device_type)
        {
            pnp_dev_notification.device_info.usb_hid.device_class = pnp_dev_status->device_info.usb_hid.device_class;
            pnp_dev_notification.device_info.usb_hid.protocol = pnp_dev_status->device_info.usb_hid.protocol;
            memcpy(pnp_dev_notification.device_info.usb_hid.device_name,pnp_dev_status->device_info.usb_hid.device_name,MAX_LENGTH_DEVICE_NAME);
        }
#endif /* ENABLE_HID_SUPPORT */

        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyAPP",".......usb notification posted to APP pnp_dev_status->device_type = %d", pnp_dev_status->device_type));

        status = OSQEasyPost(&pnp_dev_notification, sizeof(PL_PNP_DEVICE_STATUS_EX), APP_EV_QUEUE,
                            OSGetTaskID(), APP_TASK, event_type);
        /* CQ: ULive01953592 Updating the device state to NOTIFIED, to avoid same notification going twice
           to Application. Since NotifyApp() will notify, only if the device state is UPDATED
           i.e if Notified from Task254, then no need to notify from SHIM context on context switching */
        SetPnPDeviceState(pnp_dev_status->device_no, PNP_DEVICE_STATE_NOTIFIED_APP);

        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyAPP","event_type 0x%x", event_type));
    }
    else
    {
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyAPP",".......usb notification NOT posted to APP"));

        f_last_plug_event_posted_to_app = FALSE;
        status = OK;
    }
    /*CQ 966971: Added the return statement to remove PC Lint warning*/
    return(status);
}

/*******************************************************************************
 *
 * Function Name : CheckAndNotifyPNPDeviceStatusToApp
 * Description   : This function is used for usb device notification to APP along
 *                  with device information and event on App init.
 *
 * Parameters    :
 *
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void CheckAndNotifyPNPDeviceStatusToApp(void)
{
    UBYTE device_count = 0;
    PL_PNP_DEVICE_STATUS_EX pnp_dev_status;
    PNP_DEVICE_STATE dev_state = 0;

    f_post_pnp_event_to_app = TRUE;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndNotifyPNPDeviceStatusToApp","gPnPInitialized %ld f_last_plug_event_posted_to_app %ld",
            gPnPInitialized, f_last_plug_event_posted_to_app));

    if ((gPnPInitialized == 1) && (f_last_plug_event_posted_to_app == FALSE))
    {
        f_last_plug_event_posted_to_app = TRUE;
        /* For all devices that are attached currently but before xonmgr init, notify XTV */
        RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndNotifyPNPDeviceStatusToApp","gPnPInitialized"));
        for( device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count )
        {
            GetPnPDeviceState(gpnp_device_info[device_count].device_no, &dev_state);
            RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndNotifyPNPDeviceStatusToApp","In type %d dev_state %d device_type %d",
                            gpnp_device_info[device_count].bus_type, dev_state, gpnp_device_info[device_count].device_type));
            if((gpnp_device_info[device_count].bus_type != BUS_TYPE_ANY)
#ifdef ENABLE_BLUETOOTH_SUPPORT
                && (gpnp_device_info[device_count].device_type != PNP_DEVICE_BLUETOOTH)
#endif
                && (dev_state == PNP_DEVICE_STATE_UPDATED))
            {
                pnp_dev_status.bus_type = gpnp_device_info[device_count].bus_type;
                pnp_dev_status.device_type = gpnp_device_info[device_count].device_type;
                pnp_dev_status.action = DEVICE_ATTACH;
                pnp_dev_status.device_no = gpnp_device_info[device_count].device_no;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
                if (PNP_DEVICE_TUNER == gpnp_device_info[device_count].device_type)
                {
                    pnp_dev_status.device_info.usb_tuner.usb_tuner_type =
                                         gpnp_device_info[device_count].device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_type;
                    pnp_dev_status.device_info.usb_tuner.whitelisted =
                                         gpnp_device_info[device_count].device_info.usb_device_info.device_class_info.tuner_info.whitelisted;
                    pnp_dev_status.device_info.usb_tuner.usb_tuner_mode =
                                         gpnp_device_info[device_count].device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_mode;
                }
#endif
#ifdef ENABLE_HID_SUPPORT
                if(PNP_DEVICE_HID == gpnp_device_info[device_count].device_type)
                {
                    pnp_dev_status.device_info.usb_hid.device_class = gpnp_device_info[device_count].device_info.usb_device_info.device_class;
                    pnp_dev_status.device_info.usb_hid.protocol = gpnp_device_info[device_count].device_info.usb_device_info.protocol;
                    memcpy(pnp_dev_status.device_info.usb_hid.device_name,gpnp_device_info[device_count].device_info.usb_device_info.device_name,MAX_LENGTH_DEVICE_NAME);
                }
#endif /* ENABLE_HID_SUPPORT*/


                RESMGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndNotifyPNPDeviceStatusToApp","Notify APP now"));
                NotifyAPP(&pnp_dev_status, DEVICE_EVENT_PLUGGED); /* For devices that are unplugged
                bus type will be BUS_TYPE_UNKNOWN */
            }
        }
    }
}

#ifdef CORE_CONFIG_HANDLE_PNP_INIT_FOR_PVR
/*******************************************************************************
 *
 * Function Name : PnpDeviceInitForPVR
 * Description   : This function is to init the pnp required functionality which
 *                      is done in XMW_CONMGR_Init()
 * Parameters    :
 *
 * Changes       :
 * Returns       : XSTATUS_OK
 *
 ******************************************************************************/
void PnpDeviceInitForPVR(void) {
    PNP_DEVICE_INFO_EX *PnPDevInfo;
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    SHIMDeviceName device_name = {0};
#endif
    UBYTE device_count = 0;
    STATUS status = OK;

    if(1 == gPnPInitialized) {
        for( device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count ) {
            if(gpnp_device_info[device_count].bus_type != BUS_TYPE_ANY)
            {
                PnPDevInfo = &gpnp_device_info[device_count];
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                /*for internal HDD validation not required*/
                if ((PnPDevInfo->bus_type != BUS_TYPE_SATA) && (PnPDevInfo->bus_type != BUS_TYPE_ESATA))
                {
                    device_name.name = PnPDevInfo->device_info.usb_device_info.device_name;
                    device_name.length = strlen ( device_name.name );

                    status = CORESetPnpDeviceInfo(device_name, PnPDevInfo, NULL);
                }
#endif
            }
        }
    }

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    f_xconmgr_initialised = TRUE;
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
}
#endif /* CORE_HANDLE_PNP_INIT_FOR_PVR */

/*******************************************************************************
 *
 * Function Name : XMW_CONMGR_Init
 * Description   : This function is used for usb device notification to XTV
 *                  on xconmgr init.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       : XSTATUS_OK
 *
 ******************************************************************************/
XSTATUS XMW_CONMGR_Init(void)
{
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    STATUS status = OK;
    SHIMDeviceName device_name = {0};
    PNP_PARTITION_INFO *partition_element = NULL;
    OSW_STORAGE_PARTITION_INFO partition_info = { 0 };
    OSW_STATUS ret_status = (OSW_STATUS)NOT_OK;
    ULONG num_of_partitions = 0,partition_index;
    BOOLEAN internal_hdd_notified_to_xtv = FALSE;
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

    UBYTE device_count = 0;
    PNP_DEVICE_INFO_EX *PnPDevInfo;

#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
    f_post_pnp_event_to_xtv = TRUE;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONMGR_Init","gPnPInitialized %ld f_last_plug_event_posted_to_xtv %ld",
                gPnPInitialized, f_last_plug_event_posted_to_xtv));
#endif

    if ((gPnPInitialized == 1)
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
        && (f_last_plug_event_posted_to_xtv == FALSE)
#endif
        )

    {
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
        f_last_plug_event_posted_to_xtv = TRUE;
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_CONMGR_Init","f_last_plug_event_posted_to_xtv %ld", f_last_plug_event_posted_to_xtv));
#endif
        /* For all devices that are attached currently but before before xonmgr init, notify XTV */
        for( device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count )
        {
            if(gpnp_device_info[device_count].bus_type != BUS_TYPE_ANY)
            {
                PnPDevInfo = &gpnp_device_info[device_count];
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                /*for internal HDD validation not required*/
                if ((PnPDevInfo->bus_type != BUS_TYPE_SATA) && (PnPDevInfo->bus_type != BUS_TYPE_ESATA))
                {
                    device_name.name = PnPDevInfo->device_info.usb_device_info.device_name;
                    device_name.length = strlen ( device_name.name );

                    if(!internal_hdd_notified_to_xtv)
                    {
                        status = CORESetPnpDeviceInfo(device_name, PnPDevInfo, NULL);
                    }
                }
                else
                {
                    /*for internal HDD notify XTV*/
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
                    f_post_pnp_event_to_xtv = TRUE;
#endif
                    /*for internal HDD other usb devices will be considered as mediaplay device*/
                    internal_hdd_notified_to_xtv = TRUE;
                }
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
                /*for internal HDD validation not required*/
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
                if ((PnPDevInfo->bus_type == BUS_TYPE_SATA) || (PnPDevInfo->bus_type == BUS_TYPE_ESATA))
#else
                /*Wifi device notification to xtv not required*/
                if (PnPDevInfo->bus_type != BUS_TYPE_RGMII)
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
                {
                    /*for internal HDD validation not required*/
                    NotifyXTV(PnPDevInfo, DEVICE_EVENT_PLUGGED);
                }
#endif
            }
        }
    }

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    f_xconmgr_initialised = TRUE;
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

    return (XSTATUS_OK);
}

/*******************************************************************************
 *
 * Function Name : XMW_CONMGR_Close
 * Description   : This function resets pnp event flag on xconmgr close.
 *
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void XMW_CONMGR_Close(void)
{
#if defined(ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
    f_post_pnp_event_to_xtv = FALSE;
#endif
}


/*******************************************************************************
 *
 * Function Name : XMW_CONMGR_FreeEvent
 * Description   : This function resets xtv pnp device info based on xconmgr message.
 *
 *
 * Parameters    : XCONMGR_MESSAGE (IN): connection manager message.
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void XMW_CONMGR_FreeEvent (XCONMGR_MESSAGE *msg)
{
#if defined (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
    USHORT free_slot;
    for (free_slot = 0; free_slot < MAX_NUMBER_OF_PNPDEVICES; free_slot++)
    {
        if (&g_xtv_pnp_device_info[free_slot].msg == msg)
        {
            memset(&g_xtv_pnp_device_info[free_slot].msg, 0, sizeof(XCONMGR_MESSAGE));
            g_xtv_pnp_device_info[free_slot].used = FALSE;
        }
    }
#endif
}

#if defined (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT)
/*******************************************************************************
 *
 * Function Name : PostEventToXTV
 * Description   : This function is used for usb device notification to XTV along
 *                  with device information.
 *
 * Parameters    : CORE_USB_EVENT_NOTIFY (IN): device info
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
static void PostEventToXTV(CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification)
{
    USHORT free_slot;

    for (free_slot = 0; free_slot < MAX_NUMBER_OF_PNPDEVICES; free_slot++)
    {
        if (g_xtv_pnp_device_info[free_slot].used == FALSE)
        {
            break;
        }
    }

    if (free_slot != MAX_NUMBER_OF_PNPDEVICES)
    {
        if (device_event_notification->event == DEVICE_ATTACH)
        {
            g_xtv_pnp_device_info[free_slot].msg.event = XCONMGR_DEV_ADD;
        }
        else
        {
            g_xtv_pnp_device_info[free_slot].msg.event = XCONMGR_DEV_REMOVE;
        }
        /*CQ 966971: Hot plugin support for  ESATA device*/
        if(device_event_notification->pnp_device_info->bus_type == BUS_TYPE_USB)
        {
            UpdateXTVPnpUSBDeviceInfo(free_slot, device_event_notification);
        }
        /*CQ 966971: Hot plugin support for  ESATA device*/
        /* XTV is using the same structure for ESATA and USB message*/
        if(device_event_notification->pnp_device_info->bus_type == BUS_TYPE_ESATA)
        {
            UpdateXTVPnpESATADeviceInfo(free_slot, device_event_notification);
        }

        X48_CONMGR_NotifyEvent(&g_xtv_pnp_device_info[free_slot].msg);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostEventToXTV"," PNP device slot not free\n"));
    }
}
/*CQ 966971: Hot plugin support for  ESATA device*/
/*******************************************************************************
 *
 * Function Name     : UpdateXTVPnpUSBDeviceInfo
 * Description         : This function is used for updating the XTV structure USB device information
 *
 * Parameters     : free_slot: device slot
 *                       device_event_notification: USB device event notification
 * Changes          : XTV structure for USB device
 * Returns           : Nothing
 *
 ******************************************************************************/
static void UpdateXTVPnpUSBDeviceInfo(USHORT free_slot, CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification)
{
    ULONG capacity_in_gb = 0;

    /*CQ 966971: passed the array address correctly to remove the PC Lint warning*/
    memcpy(g_xtv_pnp_device_info[free_slot].msg.sysfs_dev,
    device_event_notification->pnp_device_info->device_info.usb_device_info.sysfs_path, XCONMGR_MAX_PATH);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.device_name,
    device_event_notification->pnp_device_info->device_info.usb_device_info.device_name, MAX_LENGTH_DEVICE_NAME);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.usb_port,
    device_event_notification->pnp_device_info->device_info.usb_device_info.usb_port, XCONMGR_MAX_PATH);
    g_xtv_pnp_device_info[free_slot].msg.extra_len = sizeof (XCONMGR_EXTRAINFO);
    g_xtv_pnp_device_info[free_slot].msg.extra_info = &g_xtv_pnp_extra_device_info[free_slot];
    g_xtv_pnp_device_info[free_slot].msg.extra_info->type = XCONMGR_EXINFO_USB_DEV;
    g_xtv_pnp_device_info[free_slot].msg.extra_info->info.usb_dev.vendorId =
    device_event_notification->pnp_device_info->device_info.usb_device_info.vendor_id;
    g_xtv_pnp_device_info[free_slot].msg.extra_info->info.usb_dev.productId =
    device_event_notification->pnp_device_info->device_info.usb_device_info.product_id;
    /*passed the array address correctly to remove the PC Lint warning*/
    memcpy(g_xtv_pnp_device_info[free_slot].msg.extra_info->info.usb_dev.productName,
    device_event_notification->pnp_device_info->device_info.usb_device_info.product_name, XCONMGR_MAX_USB_STR);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.extra_info->info.usb_dev.manufacturer,
    device_event_notification->pnp_device_info->device_info.usb_device_info.vendor_name, XCONMGR_MAX_USB_STR);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.extra_info->info.usb_dev.serialNumber,
    device_event_notification->pnp_device_info->device_info.usb_device_info.serial_number, XCONMGR_MAX_USB_STR);
    g_xtv_pnp_device_info[free_slot].used = TRUE;

    if (device_event_notification->pnp_device_info->device_type == PNP_DEVICE_MASS)
    {
        /*CQ 966971: Typecasted to remove the PC Lint warning*/
        g_xtv_pnp_device_info[free_slot].msg.dev_desc = (XULONG)(XCONMGR_DEV_REMOVABLE | XCONMGR_DEV_LINK_USB);
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
        g_xtv_pnp_device_info[free_slot].msg.device_no= device_event_notification->pnp_device_info->device_no;
#endif
        g_xtv_pnp_device_info[free_slot].msg.sect_size =
        device_event_notification->pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_size;
        g_xtv_pnp_device_info[free_slot].msg.num_sect_hi =
        device_event_notification->pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_high;
        g_xtv_pnp_device_info[free_slot].msg.num_sect_lo =
        device_event_notification->pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_low;
        /* Determine if it is a flash or hard disk by comparing storage capacity. If more than 64 GB,
        * it is hard disk. *4 is got by 2^32/2^30. 32 for ULONG left shift. 30 to get data in giga bytes */
        capacity_in_gb = (g_xtv_pnp_device_info[free_slot].msg.num_sect_hi * g_xtv_pnp_device_info[free_slot].msg.sect_size * 4) +
        (g_xtv_pnp_device_info[free_slot].msg.num_sect_lo * ( g_xtv_pnp_device_info[free_slot].msg.sect_size /(2^30)));

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostEventToXTV","USB device capacity:%ld\n",capacity_in_gb));
        if (capacity_in_gb > CAPACITY_IN_GB )
        {
            /*CQ 966971: Typecasted to remove the PC Lint warning*/
            g_xtv_pnp_device_info[free_slot].msg.dev_desc |= (XULONG)XCONMGR_DEV_MEDIA_HDD;
        }
        else
        {
            /*CQ 966971: Typecasted to remove the PC Lint warning*/
            g_xtv_pnp_device_info[free_slot].msg.dev_desc |= (XULONG)XCONMGR_DEV_MEDIA_FLASH;
        }
    }
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    else if (device_event_notification->pnp_device_info->device_type == PNP_DEVICE_TUNER)
    {
        g_xtv_pnp_device_info[free_slot].msg.dev_desc = (XULONG)XCONMGR_DEV_TUNER;
        g_xtv_pnp_device_info[free_slot].msg.extra_info = &g_xtv_pnp_extra_device_info[free_slot];
        g_xtv_pnp_device_info[free_slot].msg.extra_info->type = XCONMGR_EXINFO_TUNER_DEV;
        g_xtv_pnp_device_info[free_slot].msg.extra_info->info.tuner.tuner_id =
        device_event_notification->pnp_device_info->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_no;
        g_xtv_pnp_device_info[free_slot].msg.extra_info->info.tuner.tuner_type=
            GetXTVTunerTypeFromAPIType(device_event_notification->pnp_device_info->device_info.usb_device_info.device_class_info.tuner_info.usb_tuner_type);

    }
#endif
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostEventToXTV",".......usb notification posted to XTV"));


}

/*******************************************************************************
 *
 * Function Name     : UpdateXTVPnpESATADeviceInfo
 * Description       : This function is used for updating the XTV structure ESATA device information
 *
 * Parameters        : free_slot: device slot
 *                       device_event_notification: USB device event notification
 * Changes          : XTV structure for ESATA device
 * Returns           : Nothing
 *
 ******************************************************************************/
static void UpdateXTVPnpESATADeviceInfo(USHORT free_slot, CORE_PNP_DEVICE_EVENT_NOTIFY *device_event_notification)
{
    ULONG capacity_in_gb = 0;

    memcpy(g_xtv_pnp_device_info[free_slot].msg.sysfs_dev,
                device_event_notification->pnp_device_info->device_info.esata_device_info.sysfs_path, XCONMGR_MAX_PATH);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.device_name,
        device_event_notification->pnp_device_info->device_info.esata_device_info.device_name, device_event_notification->pnp_device_info->device_info.esata_device_info.device_name_length);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.usb_port,
        device_event_notification->pnp_device_info->device_info.esata_device_info.esata_port, XCONMGR_MAX_PATH);
    g_xtv_pnp_device_info[free_slot].msg.dev_desc = (XULONG)(XCONMGR_DEV_REMOVABLE | XCONMGR_DEV_LINK_ESATA);
    g_xtv_pnp_device_info[free_slot].msg.sect_size =
        device_event_notification->pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_size;
    g_xtv_pnp_device_info[free_slot].msg.num_sect_hi =
        device_event_notification->pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_count_high;
    g_xtv_pnp_device_info[free_slot].msg.num_sect_lo =
        device_event_notification->pnp_device_info->device_info.esata_device_info.device_class_info.storage.sector_count_low;
    /* Determine if it is a flash or hard disk by comparing storage capacity. If more than 64 GB,
             * it is hard disk. *4 is got by 2^32/2^30. 32 for ULONG left shift. 30 to get data in giga bytes */
    capacity_in_gb = (g_xtv_pnp_device_info[free_slot].msg.num_sect_hi * g_xtv_pnp_device_info[free_slot].msg.sect_size * 4) +
    (g_xtv_pnp_device_info[free_slot].msg.num_sect_lo * ( g_xtv_pnp_device_info[free_slot].msg.sect_size /(2^30)));

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostEventToXTV","ESATA device capacity:%ld\n",capacity_in_gb));
    if (capacity_in_gb > CAPACITY_IN_GB )
    {
        g_xtv_pnp_device_info[free_slot].msg.dev_desc |= (XULONG)XCONMGR_DEV_MEDIA_HDD;
    }
    else
    {
        g_xtv_pnp_device_info[free_slot].msg.dev_desc |= (XULONG)XCONMGR_DEV_MEDIA_FLASH;
    }
    g_xtv_pnp_device_info[free_slot].msg.extra_len = sizeof (XCONMGR_EXTRAINFO);
    g_xtv_pnp_device_info[free_slot].msg.extra_info = &g_xtv_pnp_extra_device_info[free_slot];
    g_xtv_pnp_device_info[free_slot].msg.extra_info->type = XCONMGR_EXINFO_ESATA_DEV;
    /*CQ 993871*/
    /*For ESATA device the product name does not exsist so replaced with model number. This has been updated in XTV also*/
    memcpy(g_xtv_pnp_device_info[free_slot].msg.extra_info->info.esata_dev.modelNumber,
        device_event_notification->pnp_device_info->device_info.esata_device_info.model_number, MAX_LENGTH_ESATA_MODEL_ID);
    memcpy(g_xtv_pnp_device_info[free_slot].msg.extra_info->info.esata_dev.serialNumber,
        device_event_notification->pnp_device_info->device_info.esata_device_info.serial_number, MAX_LENGTH_ESATA_SERIAL_NUMBER);
    g_xtv_pnp_device_info[free_slot].used = TRUE;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PostEventToXTV",".......ESATA notification posted to XTV\n"));

}

/*******************************************************************************
 *
 * Function Name : NotifyXTV
 * Description   : This function is used for usb device notification to XTV along
 *                  with device information and event on xonmgr init.
 *
 * Parameters    : PNP_DEVICE_INFO_EX (IN): pnp device info
 *                 HDI_PNP_DEVICE_EVENT (IN): plugged and unplugged events.
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
 /*CQ 966971: Hot plugin support for  ESATA device*/
static void NotifyXTV(PNP_DEVICE_INFO_EX *pnp_device_info, HDI_PNP_DEVICE_EVENT event)
{
    CORE_PNP_DEVICE_EVENT_NOTIFY device_event_notification;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyXTV","f_post_pnp_event_to_xtv %ld", f_post_pnp_event_to_xtv));

    /* Start notifying events only after  */
    if (f_post_pnp_event_to_xtv == TRUE)
    {
        f_last_plug_event_posted_to_xtv = TRUE;
        device_event_notification.pnp_device_info = pnp_device_info;
        device_event_notification.event = (PNP_DEVICE_ACTION)event;

        PostEventToXTV(&device_event_notification);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyXTV",".......usb notification NOT posted to XTV"));

        f_last_plug_event_posted_to_xtv = FALSE;
    }
}

/*******************************************************************************
 *
 * Function Name : CORENotifyMSDTestResultInfo
 * Description   : This API will be called by SHIM to inform the test results for
 *                 the request made earlier using the API OSWTestPnPMassStorageDevice.
 *
 * Parameters    : *test_result_info (IN): OSW_PNP_MSD_TEST_RESULT
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
OSW_STATUS CORENotifyMSDTestResultInfo (const OSW_PNP_MSD_TEST_RESULT *test_result_info)
{
    STATUS status = NOT_OK;
    PL_MSTG_TEST_RESULT response_payload;

    if (test_result_info != NULL)
    {
        response_payload.request_id = test_result_info->request_id;
        response_payload.test_type = test_result_info->test_type;
        response_payload.error_code = (MSTG_ERROR_CODE)test_result_info->result_code;
        response_payload.rdwr_test_result.read_throughput = test_result_info->read_throughput;
        response_payload.rdwr_test_result.write_throughput = test_result_info->write_throughput;

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORENotifyMSDTestResultInfo","EV_MSTG_RESULT_AVAILABLE: ID[%d] Test[%d] Error[%d] Tput[RD:%d, WR:%d]",
                        response_payload.request_id, response_payload.test_type, response_payload.error_code, response_payload.rdwr_test_result.read_throughput,
                        response_payload.rdwr_test_result.write_throughput));

        status = OSQEasyPost(&response_payload,
                      sizeof(PL_MSTG_TEST_RESULT),
                      APP_EV_QUEUE,
                      OSGetTaskID(),
                      APP_TASK,
                      EV_MSTG_RESULT_AVAILABLE);
    }

    return(status);
}
#endif /* (ENABLE_USB_XTVLITE_SUPPORT) || defined (ENABLE_HDD_EXTENDER_SUPPORT) || defined (ENABLE_LINUX_FS_SUPPORT) */

#ifdef CORE_DVRLITE_DBG
/*******************************************************************************
 *
 * Function Name : PrintXTVmsgStructure
 * Description   : debug function.
 *
 * Parameters    : PrintXTVmsgStructure (IN)
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
XSTATUS PrintXTVmsgStructure (XCONMGR_MESSAGE *msg)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","XTV X48_CONMGR_NotifyEvent XTV Structure"));

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","event %ld", msg->event));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","sysfs: %s", msg->sysfs_dev));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","device_name: %s", msg->device_name));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","usb_port: %s", msg->usb_port));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","dev_desc: 0x%x", msg->dev_desc));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","sect_size: %d", msg->sect_size));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","num_sect_hi: %d", msg->num_sect_hi));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","num_sect_lo: %d", msg->num_sect_lo));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","extra_len: %d", msg->extra_len));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","extra_type: %d", msg->extra_info->type));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","vendorId: %d", msg->extra_info->info.usb_dev.vendorId));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","productId: %d", msg->extra_info->info.usb_dev.productId));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","productName: %s", msg->extra_info->info.usb_dev.productName));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","manufacturer: %s", msg->extra_info->info.usb_dev.manufacturer));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintXTVmsgStructure","serialNumber: %s", msg->extra_info->info.usb_dev.serialNumber));

}

/*******************************************************************************
 *
 * Function Name : PrintDeviceInfoStructure
 * Description   : This function is used for PNP device information.
 *
 * Parameters    : PNP_DEVICE_INFO_EX (IN): pnp device info
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/

void PrintDeviceInfoStructure(PNP_DEVICE_INFO_EX *pnp_device_info)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","Device Info STARUCTURE ---------------------- START"));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","BusType: %d device_type: %d No: %d",
                pnp_device_info->bus_type, pnp_device_info->device_type, pnp_device_info->device_no));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","vendor_id %d", pnp_device_info->device_info.usb_device_info.vendor_id));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","product_id %d", pnp_device_info->device_info.usb_device_info.product_id));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","device_class 0x%x", pnp_device_info->device_info.usb_device_info.device_class));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","sub_class: %d", pnp_device_info->device_info.usb_device_info.sub_class));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","protocol: %d", pnp_device_info->device_info.usb_device_info.protocol));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","vendor_name: %s", pnp_device_info->device_info.usb_device_info.vendor_name));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","serial_number: %s", pnp_device_info->device_info.usb_device_info.serial_number));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","device_name: %s", pnp_device_info->device_info.usb_device_info.device_name));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","product_name: %s", pnp_device_info->device_info.usb_device_info.product_name));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","sysfs_path: %s", pnp_device_info->device_info.usb_device_info.sysfs_path));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","usb_port: %s", pnp_device_info->device_info.usb_device_info.usb_port));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","bus_speed: %d", pnp_device_info->device_info.usb_device_info.bus_speed));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","power_state: %d", pnp_device_info->device_info.usb_device_info.device_class_info.storage.power_state));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","sector_count_high: %d", pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_high));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","sector_count_low: %d", pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_count_low));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","sector_size: %d", pnp_device_info->device_info.usb_device_info.device_class_info.storage.sector_size));
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDeviceInfoStructure","Device Info STARUCTURE ---------------------- END"));
}

/*******************************************************************************
 *
 * Function Name : CoreNotifyPNPDevice_Test
 * Description   : This function is used to test CORENotifyPnPDeviceInfo.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void CoreNotifyPNPDevice_Test(BOOLEAN inserted)
{
    OSW_STATUS status = NOT_OK;
    OSW_PNP_DEV_EVENT pnp_event;
    OSW_PNP_DEV_INFO pnp_device_info;
    UBYTE dummy_string_vn[10] = "VND_INFO";
    UBYTE dummy_string_sn[10] = "SER_INFO";
    UBYTE dummy_string_dn[10] = "DEV_INFO";

    pnp_device_info.bus_type= OSW_BUS_TYPE_USB;

    pnp_device_info.bus.usb.vendor_id = 123;
    pnp_device_info.bus.usb.product_id = 123;
    pnp_device_info.bus.usb.device_class = 0x08;
    pnp_device_info.bus.usb.sub_class = 0x08;
    pnp_device_info.bus.usb.protocol = 123;
    pnp_device_info.bus.usb.vendor_name = dummy_string_vn;
    pnp_device_info.bus.usb.vendor_name_length = 8;
    pnp_device_info.bus.usb.serial_number = dummy_string_sn;
    pnp_device_info.bus.usb.serial_number_length = 8;
    pnp_device_info.bus.usb.device_name = dummy_string_dn;
    pnp_device_info.bus.usb.device_name_length = 8;
    pnp_device_info.bus.usb.busSpeed = OSW_USB_BUS_SPEED_HIGH;
    pnp_device_info.bus.usb.dev.storage.sectorCount_high = 123;
    pnp_device_info.bus.usb.dev.storage.sectorCount_low = 123;
    pnp_device_info.bus.usb.dev.storage.sectorSize = 123;
    pnp_device_info.bus.usb.dev.storage.powerState = 1;

    if (inserted == TRUE)
    {
        pnp_event = OSW_PNP_DEV_PLUGGED;
    }
    else
    {
        pnp_event = OSW_PNP_DEV_UNPLUGGED;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORENotifyPnPDeviceInfo","pnp_event %ld", pnp_event));

    status = CORENotifyPnPDeviceInfo(pnp_event, 0, &pnp_device_info);

}
#endif /*CORE_DVRLITE_DBG*/


/*******************************************************************************
 *
 * Function Name : RESDemuxInitMethods
 * Description   : Initialise internal demux methods
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
static void InitializeDemuxClassMethods(void)
{
    dmx_class.config    = XCInitDemux;
    dmx_class.end       = XCEndDemux;
}

/*******************************************************************************
 * Function Name : ConvertConsumerDeviceTypeToCoreDeviceType
 * Description   : Converts CDT to core device type
 *
 *
 * Parameters    :CONSUMER_DEV_TYPE cons_type[IN]
 *                CORE_DEVICE_TYPE *dev_type[OUT]
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
static STATUS ConvertConsumerDeviceTypeToCoreDeviceType(CONSUMER_DEV_TYPE cons_type, CORE_DEVICE_TYPE *dev_type)
{
    STATUS ret_status = OK;

    switch(cons_type)
    {
        case CDT_DECODER:
            *dev_type = DEVICE_TYPE_DECODER;
        break;
        case CDT_FILE:
            *dev_type = DEVICE_TYPE_FILE;
        break;
        case CDT_UNSPECIFIED:
            *dev_type = DEVICE_TYPE_NULL_CONSUMER;
        break;
/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD converting consumer type to device type */
        case CDT_PES_FILTER:
            *dev_type = DEVICE_TYPE_PESFILTER_CONSUMER;
        break;
/* END_IRIS_DATA */
#ifdef ENABLE_MEDIA_GATEWAY
        case CDT_DRM_TO_NETWORK:
            *dev_type = DEVICE_TYPE_NETWORK_CONSUMER;
        break;
#endif
        default:
            ret_status = NOT_OK;
        break;
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : AddNullConsumersInDemuxLink
 *  Description   : Add the null conumers at the end of supported consumers in
 *                  the demux link for the current demux
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddNullConsumersInDemuxLink(XC_DEMUX * pdemux)
{
    USHORT loop_idx         = 0;
    USHORT null_cons_cnt    = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.cons_devices, MAX_CONSUMERS, &null_cons_cnt) )
    {
        for(; ((loop_idx < XC_MAX_NUM_NULL_CONSUMERS) && (null_cons_cnt < MAX_CONSUMERS)); loop_idx++, null_cons_cnt++)
        {
            pdemux->demux_link.cons_devices[null_cons_cnt] = &(xc_null_consumers[loop_idx].cons.cons_device);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateDemuxLinksForNullConsumers
 *  Description   : If we are not finding any demux which is not capable of
 *                  recording and decoding the we will add the null consumers for
 *                  the recording supported demuxes. For Zapper boxes where none
 *                  of the demuxes are not capable of recording then we will add
 *                  null consumers for the decoding supported demuxes.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
static void UpdateDemuxLinksForNullConsumers(void)
{
    USHORT idx;

    if(f_file_consumer == TRUE)
    {
        for(idx = 0; idx < xc_num_demuxes; idx++)
        {
            if(xc_demuxes[idx].demux_device.dev_capability & DMC_HDRECORD)
            {
                AddNullConsumersInDemuxLink(&xc_demuxes[idx]);
            }
        }
    }
    else
    {
        for(idx = 0; idx < xc_num_demuxes; idx++)
        {
            if(xc_demuxes[idx].demux_device.dev_capability & DMC_DECODER)
            {
                AddNullConsumersInDemuxLink(&xc_demuxes[idx]);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : FindFreeSlotIndex
 *  Description   : Find the free slot from the respective core device class array.
 *
 *
 *  Parameters    : CORE_DEVICE_CLASS ** device_array[IN]
 *                  ULONG limit
 *                  USHORT *dev_slot[OUT]
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS FindFreeSlotIndex(CORE_DEVICE_CLASS ** device_array, ULONG limit, USHORT *dev_slot)
{
    USHORT  dev_indx    = 0;
    STATUS  status      = NOT_OK;

    for(; dev_indx < limit; dev_indx++)
    {
        if(device_array[dev_indx] == NULL)
        {
            *dev_slot = dev_indx;
            status = OK;
            break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AddAllFileProducers
 *  Description   : Update the  File Producers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_PRODUCERS.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllFileProducers( XC_DEMUX * pdemux)
{
    USHORT  prod_cnt = 0;
    USHORT  dev_indx = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.prod_devices, MAX_PRODUCERS, &prod_cnt) )
    {
        if(pdemux->demux_device.dev_capability & DMC_HDPLAYBACK)
        {
            for(; ((dev_indx < XC_MAX_NUM_PLAY_FILES) && (prod_cnt < MAX_PRODUCERS)); dev_indx++, prod_cnt++)
            {
                pdemux->demux_link.prod_devices[prod_cnt] = &(xc_play_files[dev_indx].prod.prod_device);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AddAllFileConsumers
 *  Description   : Update the  File Consumers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_PRODUCERS.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllFileConsumers( XC_DEMUX * pdemux)
{
    USHORT cons_cnt = 0;
    USHORT dev_indx = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.cons_devices, MAX_CONSUMERS, &cons_cnt) )
    {
        if (pdemux->demux_device.dev_capability & DMC_HDRECORD)
        {
            for(; ((dev_indx < XC_MAX_NUM_RECORD_FILES) && (cons_cnt < MAX_CONSUMERS)); dev_indx++, cons_cnt++)
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_record_files[dev_indx].cons.cons_device);
            }
            f_file_consumer = TRUE;
        }
    }
}

#ifdef FEATURE_SWESP
/*******************************************************************************
 *
 *  Function Name : AddAllSharedDecoderConsumers
 *  Description   : Update the Shared Deocder Consumers in demux link for the requested demux.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllSharedDecoderConsumers (XC_DEMUX * pdemux)
{
    USHORT cons_cnt = 0;
    USHORT dev_indx = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.cons_devices, MAX_CONSUMERS, &cons_cnt))
    {
        if (pdemux->shared_decoder_support == TRUE)
        {
            for(; ((dev_indx < CORE_MAX_NUM_SHARED_DECODERS) && (cons_cnt < MAX_CONSUMERS)); dev_indx++, cons_cnt++)
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_shared_decoders[dev_indx].cons.cons_device);
            }
        }
    }

    return;
}
#endif /* FEATURE_SWESP */

/*******************************************************************************
 *
 *  Function Name : AddAllNULLConsumers
 *  Description   : Update the  Null Consumers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_PRODUCERS.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllNULLConsumers( XC_DEMUX * pdemux)
{
    USHORT cons_cnt = 0;
    USHORT dev_indx = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.cons_devices, MAX_CONSUMERS, &cons_cnt) )
    {
        if((!(pdemux->demux_device.dev_capability & DMC_HDRECORD))
            && (!(pdemux->demux_device.dev_capability & DMC_DECODER))
#ifndef ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE
#ifdef FEATURE_SWESP
            /* NULL consumer is not applicable for virtual demux also */
            &&(!(pdemux->shared_decoder_support == TRUE))
#elif defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
            /* NULL consumer is not applicable for reserved demux */
            &&(!(pdemux->reserved_for_live_via_swtsp == TRUE))
#endif
#endif /* ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE */
          )
        {
            for(; ((dev_indx < XC_MAX_NUM_NULL_CONSUMERS) && (cons_cnt < MAX_CONSUMERS)); dev_indx++, cons_cnt++)
            {
                    pdemux->demux_link.cons_devices[cons_cnt] = &(xc_null_consumers[dev_indx].cons.cons_device);
            }
            f_null_consumer = TRUE;
        }
    }

}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
/*******************************************************************************
 *
 *  Function Name : AddAllPesFilterConsumers
 *  Description   : Update the PesFilter Consumers in demux link for the requested demux.
 *                  Demux Link carries the address of each supported XC_PRODUCERS.
 *
 *  Parameters    : XC_DEMUX * pdemux
 *  Changes       : demux_link
 *  Returns       : none
 *
 ******************************************************************************/
static void AddAllPesFilterConsumers(XC_DEMUX *pdemux)
{
    USHORT cons_cnt = 0;
    USHORT dev_indx = 0;

    if(OK == FindFreeSlotIndex(pdemux->demux_link.cons_devices, MAX_CONSUMERS, &cons_cnt) )
    {
        if ((pdemux->num_data_filters > 0u)
#ifndef ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE
#ifdef FEATURE_SWESP
            /* PES filtering not possible in substitution shared decoder virtual demux */
            && (pdemux->shared_decoder_support != TRUE)
#elif defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
            /* PES filtering not possible for reserved demux */
            &&(!(pdemux->reserved_for_live_via_swtsp == TRUE))
#endif
#endif /* ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE */
           )
        {
            for(; ((dev_indx < XC_MAX_PESFILTER_CONSUMERS) && (cons_cnt < MAX_CONSUMERS)); dev_indx++, cons_cnt++)
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_pesfilter_consumers[dev_indx].cons.cons_device);
            }
        }
    }
}
#endif /* FEATURE_DAI_SCD || IRIS_DATA_FILTER_ON_SCD_XCONN */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_MEDIA_GATEWAY
static void AddAllNetworkConsumers( XC_DEMUX * pdemux)
{
    USHORT cons_cnt = 0;
    USHORT dev_indx;

    for(dev_indx = 0; dev_indx < MAX_CONSUMERS; dev_indx++)
    {
        if(pdemux->demux_link.cons_devices[dev_indx] == NULL)
        {
            cons_cnt = dev_indx;
            break;
        }
    }

    if (pdemux->demux_device.dev_capability & DMC_HDRECORD)
    {
        for(dev_indx = 0; dev_indx < XC_MAX_NUM_NETWORK_CONSUMERS; dev_indx++)
        {
            if(cons_cnt < MAX_CONSUMERS)
            {
                pdemux->demux_link.cons_devices[cons_cnt] = &(xc_network_consumers[dev_indx].cons.cons_device);
                cons_cnt++;
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "AddAllNetworkConsumers",
                            "Not expected dev_indx %d cons_cnt %d XC_MAX_NUM_NETWORK_CONSUMERS %d",
                            dev_indx, cons_cnt, XC_MAX_NUM_NETWORK_CONSUMERS));
            }
        }
    }

}
#endif /* ENABLE_MEDIA_GATEWAY */

/*******************************************************************************
 *
 *  Function Name : RESGetProducerForGivenDemux
 *  Description   : Get the producer for the given producer type and demux
 *
 *  Parameters    : CORE_DEVICE_STATE prod_dev_state
 *                  PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  DEVICE_NO demux_no [IN]
 *
 *  Changes       : DEVICE_NO * prod_dev_no[OUT]
 *  Returns       : none
 *
 ******************************************************************************/
 static void RESGetProducerForGivenDemux(  CORE_DEVICE_STATE prod_dev_state,
                            PRODUCER_DEV_TYPE prod_dev_type,
                            DEVICE_NO demux_no,
                            DEVICE_NO * prod_dev_no)
{
    CORE_DEVICE_TYPE    core_dev_type   = DEVICE_TYPE_INVALID;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    PROD_DEVICE_STATE   connectivity    = PROD_DEV_NOT_USED;
#endif
    ULONG               sub_dev_type    = INVALID_DEVICE_SUB_TYPE;
    USHORT              loop_idx        = 0;

    RESGetDeviceTypeAndSubType(prod_dev_type, &core_dev_type, &sub_dev_type);

    /* Get all the producers of the requested type from the demux link of the given demux */
    for(; loop_idx < MAX_PRODUCERS; loop_idx++)
    {
        if(xc_demuxes[demux_no].demux_link.prod_devices[loop_idx] != NULL)
        {
            if(((xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_type == core_dev_type)
#ifdef ENABLE_USB_FRONTEND_SUPPORT /* CQ:02253805 */
                || ((core_dev_type == DEVICE_TYPE_TUNER) && (xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_type == DEVICE_TYPE_PLUGGABLE_TUNER))
#endif
                )
                && (xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_sub_type == sub_dev_type)
                &&(xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_state == prod_dev_state )
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
                &&(!IsMaxXconnsForABRReached())
#endif
            )
            {
#ifdef ENABLE_USB_FRONTEND_SUPPORT /*CQ 01121241*/

                (void)RESGetProducerDeviceState(xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_no,
                                                prod_dev_type,
                                                &connectivity);
                if((connectivity == PROD_DEV_INT) ||
                (connectivity == PROD_DEV_EXT_CONNECTED)) /*producer must be connected
                                                  (it can be disconnected in case of external USB tuner)*/
#endif

                {
                   *prod_dev_no = xc_demuxes[demux_no].demux_link.prod_devices[loop_idx]->dev_no;
                   break;
                }
            }
        }
        else
        {
            break;
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : RESGetProducerForGivenConsumer
 *  Description   : Get the producer for the given producer type and given consumer
 *                  Ignores the demux state.
 *
 *  Parameters    : CORE_DEVICE_STATE prod_dev_state [IN]
 *                  PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *
 *  Changes       : CONN_PATH *connection_path
 *  Returns       : none
 *
 ******************************************************************************/

 STATUS RESGetProducerForGivenConsumer( CORE_DEVICE_STATE prod_dev_state,
                                       PRODUCER_DEV_TYPE prod_dev_type,
                                       CONSUMER_DEV_TYPE cons_dev_type,
                                       CONN_PATH *connection_path)
{
    CORE_DEVICE_TYPE    dev_type    = DEVICE_TYPE_INVALID;
    STATUS              ret_status  = NOT_OK;
    DEVICE_NO           prod_dev_no = INVALID_DEVICE;
    USHORT              demux_no    = 0;
    USHORT              cons_no     = 0;

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &dev_type);
    for(; demux_no < xc_num_demuxes; demux_no++)
    {
        for(cons_no = 0; cons_no < MAX_CONSUMERS; cons_no++)
        {
            if((xc_demuxes[demux_no].demux_link.cons_devices[cons_no] != NULL) &&
                (xc_demuxes[demux_no].demux_link.cons_devices[cons_no]->dev_type == dev_type) &&
                (xc_demuxes[demux_no].demux_link.cons_devices[cons_no]->dev_no == connection_path->cons_no))
            {
                RESGetProducerForGivenDemux(prod_dev_state, prod_dev_type, xc_demuxes[demux_no].demux_device.dev_no, &prod_dev_no);
                if(prod_dev_no != INVALID_DEVICE)
                {
                    connection_path->producer_no = prod_dev_no;
                     ret_status = OK;
                    return (ret_status);
                }
                else
                {
                    break;
                }
            }

        }

    }
    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : RESGetConsumer
 *  Description   : For the given demux and producer , get all the consumers of
 *                  the requested type.This information can be obtained from
 *                  demux link of the requested demux.
 *
 *  Parameters    : CORE_DEVICE_STATE cons_dev_state,
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *
 *  Changes       : CONN_PATH *connection_path
 *  Returns       : none
 *
 ******************************************************************************/
STATUS RESGetConsumer(  CORE_DEVICE_STATE cons_dev_state,
                        CONSUMER_DEV_TYPE cons_dev_type,
                        CONN_PATH *connection_path)
{
    CORE_DEVICE_TYPE    dev_type    = DEVICE_TYPE_INVALID;
    STATUS              ret_status  = NOT_OK;
    USHORT              cons_no     = 0;

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &dev_type);
    for(; cons_no < MAX_CONSUMERS; cons_no++)
    {
        if(xc_demuxes[connection_path->demux_no].demux_link.cons_devices[cons_no] != NULL)
        {
            if((xc_demuxes[connection_path->demux_no].demux_link.cons_devices[cons_no]->dev_type == dev_type) &&
                ( xc_demuxes[connection_path->demux_no].demux_link.cons_devices[cons_no]->dev_state == cons_dev_state) )
            {
                connection_path->cons_no = xc_demuxes[connection_path->demux_no].demux_link.cons_devices[cons_no]->dev_no;
                ret_status = OK;
                break;
            }
        }
        else
        {
            break;
        }
    }

    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : RESGetProducerDemux
 *  Description   : For the given consumer , get all the available demuxes and
 *                  producers ofthe requested type.
 *
 *  Parameters    : CORE_DEVICE_STATE prod_dev_state [IN]
 *                  PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *                  BOOLEAN dai_live_service  [IN]
 *
 *  Changes       : CONN_PATH *connection_path
 *  Returns       : none
 *
 ******************************************************************************/
STATUS RESGetProducerDemux(  CORE_DEVICE_STATE prod_dev_state,
                            PRODUCER_DEV_TYPE prod_dev_type,
                            CONSUMER_DEV_TYPE cons_dev_type,
                            BOOLEAN   dai_live_service,
                            CONN_PATH *connection_path )
{
    CORE_DEVICE_TYPE    dev_type    = DEVICE_TYPE_INVALID;
    STATUS              ret_status  = NOT_OK;
    DEVICE_NO           prod_dev_no = INVALID_DEVICE;
    USHORT              demux_idx   = 0;
    USHORT              cons_idx    = 0;
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
    CORE_DEVICE_TYPE    core_dev_type = DEVICE_TYPE_INVALID;
    ULONG               sub_dev_type  = INVALID_DEVICE_SUB_TYPE;
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &dev_type);
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
    if (RESGetDeviceTypeAndSubType(prod_dev_type, &core_dev_type, &sub_dev_type) == OK)
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */
    {
        for(; demux_idx < xc_num_demuxes; demux_idx++)
        {
            if(xc_demuxes[demux_idx].demux_device.dev_state == DEVICE_UNALLOCATED)
            {
                for(cons_idx = 0; cons_idx < MAX_CONSUMERS; cons_idx++)
                {
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
                    if ((xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx] != NULL) &&
                       /* other than live xconn type will proceed with below condition. */
                       (((xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == dev_type) &&
                       (!((core_dev_type == DEVICE_TYPE_TUNER) && (dev_type == DEVICE_TYPE_DECODER)))) ||

#ifndef ENABLE_DEMUX_SELECTION_FOR_DAI_SERVICE
                       ((core_dev_type == DEVICE_TYPE_TUNER) && (dev_type == DEVICE_TYPE_DECODER) &&
                       /*
                        * DAI Live service via SWTSP requires REMUX to be attached to
                        * the TUNER TSCHANNEL allocated by CORE
                        */
                       (((dai_live_service == TRUE) && (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == DEVICE_TYPE_FILE)) ||
                        /* non DAI service requires decoder device to be attached to TUNER TSCHANNEL */
                       ((dai_live_service == FALSE) && (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == dev_type))))
#else
                       /* For Live service demux selection */
                       (((core_dev_type == DEVICE_TYPE_TUNER) && (dev_type == DEVICE_TYPE_DECODER)) &&
                       /*
                        * DAI Live service via SWTSP requires REMUX to be attached to
                        * the TUNER TSCHANNEL allocated by CORE
                        */
                       ((( dai_live_service == TRUE) && (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == DEVICE_TYPE_FILE) &&
                       (xc_demuxes[demux_idx].reserved_for_live_via_swtsp != TRUE)) ||
                        /* non DAI service requires decoder device to be attached to TUNER TSCHANNEL */
                       (( dai_live_service == FALSE) && (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == dev_type))))
#endif
                       ) &&
                       (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_no == connection_path->cons_no))
#else
                    if ((xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx] != NULL) &&
                       (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == dev_type) &&
                       (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_no == connection_path->cons_no))
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */
                    {
                        RESGetProducerForGivenDemux(prod_dev_state, prod_dev_type, xc_demuxes[demux_idx].demux_device.dev_no, &prod_dev_no);
                        if(prod_dev_no != INVALID_DEVICE)
                        {
                            connection_path->producer_no = prod_dev_no;
                            connection_path->demux_no = xc_demuxes[demux_idx].demux_device.dev_no;
                            ret_status = OK;
                            return (ret_status);
                        }
                        else
                        {
                            break;
                        }
                    }
                }
            }
        }
    }
    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : RESGetDemux
 *  Description   : For the given producer and consumer , get all the
 *                  available demuxes.
 *
 *  Parameters    : CORE_DEVICE_STATE demux_dev_state [IN]
 *                  PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *
 *  Changes       : CONN_PATH *connection_path
 *  Returns       : none
 *
 ******************************************************************************/
 STATUS RESGetDemux(  CORE_DEVICE_STATE demux_dev_state,
                    PRODUCER_DEV_TYPE prod_dev_type,
                    CONSUMER_DEV_TYPE cons_dev_type,
                    CONN_PATH *connection_path )
{
    CORE_DEVICE_TYPE    core_dev_type   = DEVICE_TYPE_INVALID;
    CORE_DEVICE_TYPE    cons_type       = DEVICE_TYPE_INVALID;
    ULONG               sub_dev_type    = INVALID_DEVICE_SUB_TYPE;
    STATUS              ret_status      = NOT_OK;
    USHORT              demux_no        = 0;
    USHORT              cons_idx        = 0;
    USHORT              prod_idx        = 0;

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &cons_type);
    if(RESGetDeviceTypeAndSubType(prod_dev_type, &core_dev_type, &sub_dev_type) == OK)
    {
        for(; demux_no< xc_num_demuxes; demux_no++)
        {
            if(xc_demuxes[demux_no].demux_device.dev_state == demux_dev_state)
            {
                for(cons_idx = 0; cons_idx < MAX_CONSUMERS; cons_idx++)
                {
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
                    if ((xc_demuxes[demux_no].demux_link.cons_devices[cons_idx] != NULL) &&
                       /* other than live xconn type will proceed with below condition. */
                       (((xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_type == cons_type) &&
                       (!((core_dev_type == DEVICE_TYPE_TUNER) && (cons_type == DEVICE_TYPE_DECODER)))) ||
                         /*
                          * Allocate demux device with remux support for live via swtsp xconnection
                          * There is possibility of all demux device won't attach remux device, so this
                          * condition ensure that demux device allocated for Live via swtsp will support
                          * remux device.
                          */
                       ((core_dev_type == DEVICE_TYPE_TUNER) && (cons_type == DEVICE_TYPE_DECODER) &&
                       (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_type == DEVICE_TYPE_FILE))) &&
                       (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_no == connection_path->cons_no))
#else
                    if ((xc_demuxes[demux_no].demux_link.cons_devices[cons_idx] != NULL) &&
                       (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_type == cons_type) &&
                       (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_no == connection_path->cons_no))
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */
                    {
                        for(prod_idx = 0; prod_idx < MAX_PRODUCERS; prod_idx++)
                        {
                            if((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx] != NULL) &&
                                ((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == core_dev_type)
#ifdef ENABLE_USB_FRONTEND_SUPPORT /* CQ:02253805 */
                                || ((core_dev_type == DEVICE_TYPE_TUNER) && (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == DEVICE_TYPE_PLUGGABLE_TUNER))
#endif
                                ) &&
                                (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_sub_type == sub_dev_type) &&
                                (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_no == connection_path->producer_no)
                            )
                            {
                                connection_path->demux_no = xc_demuxes[demux_no].demux_device.dev_no;
                                ret_status = OK;
                                return (ret_status);
                            }
                        }
                    }
                }
            }
        }
    }
    return (ret_status);
}

/*******************************************************************************
 *
 * Function Name : RESGetProducerClass
 * Description   : This will avoid storing of function pointers getting in
 *                 XC_PRODUCER for each instance.
 *                 Provides the producer class where the corresponding
 *                 function pointers are defined.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
STATUS RESGetProducerClass(CORE_DEVICE_TYPE prod_type, ULONG sub_dev_type, PRODUCER_CLASS **prod_class)
{
    STATUS status = OK;

    switch(prod_type)
    {
        case DEVICE_TYPE_TUNER:
        case DEVICE_TYPE_PLUGGABLE_TUNER: /* CQ:02253805 */
            *prod_class = &rf_class;
        break;
        case DEVICE_TYPE_FILE:
            *prod_class = &file_prod_class;
        break;
        case DEVICE_TYPE_NW_PRODUCER:
            if((ULONG)DEVICE_NW_PROD_MEMORY == sub_dev_type)
            {
                *prod_class = &nwf_class;
            }
            else
            {
                *prod_class = &ip_class;
            }
        break;
        default:
            status = NOT_OK;
        break;
    }
    return status;
}

/*******************************************************************************
 *
 * Function Name : RESGetConsumerClass
 * Description   : This will avoid storing of function pointers getting in
 *                 XC_CONSUMER for each instance.
 *                 Provides the consumer class where the corresponding
 *                 function pointers are defined.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
STATUS RESGetConsumerClass(CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class)
{
    STATUS status = OK;

    switch(cons_type)
    {
        case DEVICE_TYPE_DECODER:
            *cons_class = &dec_cons_class;
        break;
        case DEVICE_TYPE_FILE:
            *cons_class = &file_cons_class;
        break;
        case DEVICE_TYPE_NULL_CONSUMER:
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to get consumer class */
        case DEVICE_TYPE_PESFILTER_CONSUMER:
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
            *cons_class = &null_cons_class;
        break;
        case DEVICE_TYPE_TRANSCODER:
            *cons_class = &trans_cons_class;
        break;
#ifdef ENABLE_MEDIA_GATEWAY
        case DEVICE_TYPE_NETWORK_CONSUMER:
            *cons_class = &network_cons_class;
        break;
#endif /* ENABLE_MEDIA_GATEWAY */
        case DEVICE_TYPE_DUMMY_CONSUMER:
            *cons_class = &dummy_cons_class;
        break;
        default:
            status = NOT_OK;
        break;
    }
    return status;
}

/*******************************************************************************
 *
 * Function Name : RESGetDemuxClass
 * Description   : This will avoid storing of function pointers getting in
 *                 XC_DEMUX for each instance.
 *                 Provides the demux class where the corresponding
 *                 function pointers are defined.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
STATUS RESGetDemuxClass(DEMUX_CLASS **demux_class)
{
    STATUS status = OK;

    *demux_class = &dmx_class;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RESCheckNullConsToBeDestroyedForProd
 *  Description   : Checks null xconn has to be destroyed to free the producer,
 *
 *  Parameters    : PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *                  BOOLEAN null_present [IN]
 *                  UBYTE null_frontend_number [IN]
 *
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN RESCheckNullConsToBeDestroyedForProd( PRODUCER_DEV_TYPE prod_dev_type,
                                            CONSUMER_DEV_TYPE cons_dev_type,
                                            BOOLEAN null_present,
                                            UBYTE null_frontend_number
                                            )
{
    CORE_DEVICE_TYPE    core_dev_type               = DEVICE_TYPE_INVALID;
    CORE_DEVICE_TYPE    cons_type                   = DEVICE_TYPE_INVALID;
    ULONG               sub_dev_type                = INVALID_DEVICE_SUB_TYPE;
    USHORT              demux_no                    = 0;
    USHORT              cons_idx                    = 0;
    USHORT              prod_idx                    = 0;
    BOOLEAN             is_null_destruction_helpful = FALSE;

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &cons_type);

    if(RESGetDeviceTypeAndSubType(prod_dev_type, &core_dev_type, &sub_dev_type) == OK)
    {
        for(demux_no = 0; demux_no < xc_num_demuxes; demux_no++)
        {
             for(cons_idx = 0; cons_idx < MAX_CONSUMERS; cons_idx++)
            {
                if((xc_demuxes[demux_no].demux_link.cons_devices[cons_idx] != NULL) &&
                    (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_type == cons_type) )
                {
                    for(prod_idx = 0; prod_idx < MAX_PRODUCERS; prod_idx++)
                    {
                        if((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx] != NULL) &&
                            ((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == core_dev_type)
#ifdef ENABLE_USB_FRONTEND_SUPPORT /* CQ:02253805 */
                            || ((core_dev_type == DEVICE_TYPE_TUNER) && (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == DEVICE_TYPE_PLUGGABLE_TUNER))
#endif
                            ) &&
                            (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_sub_type == sub_dev_type)
                        )
                        {
                            if( xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_state != DEVICE_UNALLOCATED)
                            {
                                if((null_present == TRUE ) &&
                                ( xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_no == null_frontend_number ) )
                                {
                                    is_null_destruction_helpful = TRUE;
                                }

                            }
                            else
                            {   /* Not necessary to destroy NULL since there is
                                 * another tuner which is free */
                                return (FALSE);
                            }
                        }
                    }
                }
            }
        }

    }
    return (is_null_destruction_helpful);
}

/*******************************************************************************
 *
 *  Function Name : RESCheckNullConsToBeDestroyedForDemux
 *  Description   : Checks null xconn has to be destroyed to free the demux
 *
 *  Parameters    : PRODUCER_DEV_TYPE prod_dev_type [IN]
 *                  CONSUMER_DEV_TYPE cons_dev_type [IN]
 *                  DEVICE_NO null_demux_no [IN]
 *                  UBYTE null_frontend_number [IN]
 *
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN RESCheckNullConsToBeDestroyedForDemux( PRODUCER_DEV_TYPE prod_dev_type,
                                            CONSUMER_DEV_TYPE cons_dev_type,
                                            DEVICE_NO null_demux_no,
                                            DEVICE_NO frontend_device_number
                                             )
{
    CORE_DEVICE_TYPE    core_dev_type   = DEVICE_TYPE_INVALID;
    CORE_DEVICE_TYPE    cons_type       = DEVICE_TYPE_INVALID;
    ULONG               sub_dev_type    = INVALID_DEVICE_SUB_TYPE;
    USHORT              demux_no        = 0;
    USHORT              cons_idx        = 0;
    USHORT              prod_idx        = 0;
    BOOLEAN             is_null_destruction_helpful = FALSE;

    ConvertConsumerDeviceTypeToCoreDeviceType(cons_dev_type, &cons_type);
    if(RESGetDeviceTypeAndSubType(prod_dev_type, &core_dev_type, &sub_dev_type) == OK)
    {
        for(; demux_no< xc_num_demuxes; demux_no++)
        {
             for(cons_idx = 0; cons_idx < MAX_CONSUMERS; cons_idx++)
            {
                if((xc_demuxes[demux_no].demux_link.cons_devices[cons_idx] != NULL) &&
                    (xc_demuxes[demux_no].demux_link.cons_devices[cons_idx]->dev_type == cons_type) )
                {
                    for(prod_idx = 0; prod_idx < MAX_PRODUCERS; prod_idx++)
                    {
                        if((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx] != NULL) &&
                            ((xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == core_dev_type)
#ifdef ENABLE_USB_FRONTEND_SUPPORT /* CQ:02253805 */
                            || ((core_dev_type == DEVICE_TYPE_TUNER) && (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_type == DEVICE_TYPE_PLUGGABLE_TUNER))
#endif
                            ) &&
                            (xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_sub_type == sub_dev_type) &&
                            ( xc_demuxes[demux_no].demux_link.prod_devices[prod_idx]->dev_no == frontend_device_number )
                        )
                        {

                            if( xc_demuxes[demux_no].demux_device.dev_state != DEVICE_UNALLOCATED)
                            {
                                if( xc_demuxes[demux_no].demux_device.dev_no == null_demux_no )
                                {
                                    is_null_destruction_helpful = TRUE;
                                }

                            }
                            else
                            {   /* Not necessary to destroy NULL since there is
                                 * another demux which is free */
                                return (FALSE);
                            }
                        }
                    }
                }
            }
        }

    }
    return (is_null_destruction_helpful);
}

/*******************************************************************************
 *
 *  Function Name : RESIsTunerFreeForNULL
 *  Description   : Returns TRUE if there is a free tuner of given type for
 *                  NULL consumer x-connection.
 *
 *  Parameters    : PRODUCER_DEV_TYPE prod_dev_type[IN]
 *  Changes       :
 *  Returns       : TRUE - If there is a free tuner.
 *                : FALSE - If there are no free tuners.
 ******************************************************************************/
BOOLEAN RESIsTunerFreeForNULL(PRODUCER_DEV_TYPE prod_dev_type)
{
    BOOLEAN             ret_value                   = FALSE;
    BOOLEAN             is_null_consumer_creation   = TRUE;
    DEVICE_NO           prod_dev_no                 = INVALID_DEVICE;
    USHORT              demux_idx                   = 0;
    USHORT              cons_idx                    = 0;


    for(demux_idx = 0; demux_idx < xc_num_demuxes; demux_idx++)
    {
        for(cons_idx = 0; cons_idx < MAX_CONSUMERS; cons_idx++)
        {
            if((xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx] != NULL) &&
                (xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx]->dev_type == DEVICE_TYPE_NULL_CONSUMER)
                )
            {
                RESGetProducerForGivenDemux(DEVICE_UNALLOCATED, prod_dev_type, xc_demuxes[demux_idx].demux_device.dev_no, &prod_dev_no);

                if(prod_dev_no != INVALID_DEVICE)
                {
                    ret_value = TRUE;

                }
                else
                {
                    RESGetProducerForGivenDemux(DEVICE_ALLOCATED, prod_dev_type, xc_demuxes[demux_idx].demux_device.dev_no, &prod_dev_no);
                    if(prod_dev_no != INVALID_DEVICE)
                    {
                        is_null_consumer_creation = XCCheckForNullConsumerCreationWithLNBNo(prod_dev_no);

                    }
                }
            }
            else if(xc_demuxes[demux_idx].demux_link.cons_devices[cons_idx] == NULL)
            {
                break;
            }
        }

    }
    if(!is_null_consumer_creation)
    {
        ret_value = is_null_consumer_creation;
    }

    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : RESGetDemuxList
 *  Description   : Returns the list of DEMUXes available in the system.
 *                  Used by SVM_XCON_RESMON module to check availability of
 *                  resources without actually allocating/releasing it.
 *
 *  Parameters    : XC_DEMUX **pdemux[OUT]
 *                  DEVICE_NO *p_num_demuxes[OUT]
 *
 ******************************************************************************/
void RESGetDemuxList(XC_DEMUX **pdemux, DEVICE_NO *p_num_demuxes)
{
    *pdemux = xc_demuxes;
    *p_num_demuxes = xc_num_demuxes;
}

/*******************************************************************************
 *
 *  Function Name : ConvertApiTunerNoToCoreTunerNo
 *  Description   : Returns TRUE if there is a free tuner of given type for
 *                  NULL consumer x-connection.
 *
 *  Parameters    : PRODUCER_DEV_TYPE prod_dev_type[IN]
 *                  ULONG tuner_in[IN]
 *                  ULONG *tuner_out[OUT]
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConvertApiTunerNoToCoreTunerNo(PRODUCER_DEV_TYPE prod_type, ULONG tuner_in, ULONG *tuner_out)
{
    STATUS ret_status   = NOT_OK;
    USHORT idx          = 0;
    USHORT tuner_no     = 0;

    switch(prod_type)
    {
        case PDT_SATFRONTEND:
            for(; idx < CORE_MAX_NUM_RF_FE; idx++)
            {
                if((xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_SAT) &&
                    (tuner_no == tuner_in))
                {
                    *tuner_out = xc_rf_frontends[idx].prod.prod_device.dev_no;
                    ret_status = OK;
                    break;
                }
                else if(xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_SAT)
                {
                    tuner_no++;
                }
            }
        break;
        case PDT_CABLEFRONTEND:
            for(; idx < CORE_MAX_NUM_RF_FE; idx++)
            {
                if((xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_CABLE) &&
                    (tuner_no == tuner_in))
                {
                    *tuner_out = xc_rf_frontends[idx].prod.prod_device.dev_no;
                    ret_status = OK;
                    break;
                }
                else if(xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_CABLE)
                {
                    tuner_no++;
                }
            }
        break;
      case PDT_DTTVFRONTEND:
            for(; idx < CORE_MAX_NUM_RF_FE; idx++)
            {
                if((xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_TERR) &&
                    (tuner_no == tuner_in))
                {
                    *tuner_out = xc_rf_frontends[idx].prod.prod_device.dev_no;
                    ret_status = OK;
                    break;
                }
                else if(xc_rf_frontends[idx].prod.prod_device.dev_sub_type & (ULONG)DEVICE_TUNER_TERR)
                {
                    tuner_no++;
                }
            }
    break;
    case PDT_IPFRONTEND:
        tuner_no = XCGetNumberOfIPFrontends();
        if(tuner_in < tuner_no)
        {
            *tuner_out = tuner_in;
            ret_status = OK;
        }
    break;
    case PDT_MEMORYFRONTEND:
        tuner_no = XCGetNumberOfNwfFrontends();
         if(tuner_in < tuner_no)
        {
            *tuner_out = tuner_in;
            ret_status = OK;
        }
    break;
    default:
        break;

    }
    return ret_status;
}

#ifdef CDI
/*******************************************************************************
 *
 * Function Name : ConvertCoreFrontEndTypeToApiType
 * Description   : This function is used to get the frontend type from producer
 *                 device type
 *
 * Parameters    : prod_type (IN): Producer device type
 *                 frontend_type (OUT): frontend type
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
STATUS ConvertCoreFrontEndTypeToApiType(FRONTEND_TYPE *frontend_type, PRODUCER_DEV_TYPE prod_type)
{
    STATUS ret_status = OK;

    switch(prod_type)
    {
        case PDT_SATFRONTEND:
            *frontend_type = SATELLITE_FRONTEND;
            break;

        case PDT_CABLEFRONTEND:
            *frontend_type = CABLE_FRONTEND;
            break;

        case PDT_IPFRONTEND:
            *frontend_type = IP_FRONTEND;
            break;

        case PDT_MEMORYFRONTEND:
#if defined(IPSERVICE_ON_MEMORY_FRONTEND)||defined(ENABLE_ABR_LIVE_STREAMING)
            *frontend_type = IP_FRONTEND;
#else
            *frontend_type = NWF_FRONTEND;
#endif /* IPSERVICE_ON_MEMORY_FRONTEND */
            break;

        case PDT_DTTVFRONTEND:
            *frontend_type = TERRESTRIAL_FRONTEND;
            break;

        case PDT_UNSPECIFIED:
        default:/*-lint fallthrough intentional*/
            *frontend_type = INVALID_FRONTEND;
            ret_status = NOT_OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 * Function Name : ConvertCoreFrontEndSubTypeToApiSubType
 * Description   : This function is used to get the frontend sub type from producer
 *                 device sub type
 *
 * Parameters    : prod_sub_type (IN): Producer device type
 *                 frontend_sub_type (OUT): frontend type
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
static STATUS ConvertCoreFrontEndSubTypeToApiSubType(FRONTEND_SUB_TYPE *frontend_sub_type, PRODUCER_DEV_SUB_TYPE prod_sub_type)
{
    STATUS ret_status = OK;

    switch(prod_sub_type)
    {
        case PRODUCER_DEV_SUB_TYPE_TS:
            *frontend_sub_type = FRONTEND_SUB_TYPE_TS;
            break;

        case PRODUCER_DEV_SUB_TYPE_NONTS:
        case PRODUCER_DEV_SUB_TYPE_NONTS_SECURE:
            *frontend_sub_type = FRONTEND_SUB_TYPE_NON_TS;
            break;

        case PRODUCER_DEV_SUB_TYPE_ABR:
            *frontend_sub_type = FRONTEND_SUB_TYPE_ABR;
            break;

        case PRODUCER_DEV_SUB_TYPE_IPSTREAMING:
            *frontend_sub_type = FRONTEND_SUB_TYPE_IP_STREAMING;
            break;

        case PRODUCER_DEV_SUB_TYPE_IP_UDP_VOD:
            *frontend_sub_type = FRONTEND_SUB_TYPE_IP_UDP_VOD;
            break;

        case PRODUCER_DEV_SUB_TYPE_ABR_VOD:
            *frontend_sub_type = FRONTEND_SUB_TYPE_ABR_VOD;
            break;

        case PRODUCER_DEV_SUB_TYPE_UNAVAILABLE:
        default:
            *frontend_sub_type = FRONTEND_SUB_TYPE_UNAVAILABLE;
            ret_status = NOT_OK;
    }

    return ret_status;
}
#endif


#ifdef ENABLE_BLUETOOTH_SUPPORT
void SetBluetoothDeviceNotification(BOOLEAN  status)
{
    UBYTE device_count = 0;
    PNP_DEVICE_INFO_EX *PnPDevInfo;
    PL_PNP_DEVICE_STATUS_EX pnp_dev_status;
    PNP_DEVICE_STATE dev_state;

    f_notify_bluetooth = status;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetBluetoothDeviceNotification",
            "f_notify_bluetooth %ld, gPnPInitialized %ld",
            f_notify_bluetooth,
            gPnPInitialized));

    if ((f_notify_bluetooth == TRUE) && (gPnPInitialized == 1))
    {
        /* Notify all currently attached bluetooth devices. */
        for (device_count = 0; device_count < MAX_NUMBER_OF_PNPDEVICES; ++device_count)
        {
            GetPnPDeviceState(gpnp_device_info[device_count].device_no, &dev_state);

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SetBluetoothDeviceNotification",
                        "BUS %u Dev No %u State %u Dev Type %u",
                        gpnp_device_info[device_count].bus_type,
                        gpnp_device_info[device_count].device_no,
                        dev_state,
                        gpnp_device_info[device_count].device_type));

            if((dev_state == PNP_DEVICE_STATE_UPDATED)
                && (gpnp_device_info[device_count].bus_type != BUS_TYPE_ANY)
                && (gpnp_device_info[device_count].device_type == PNP_DEVICE_BLUETOOTH))
            {
                pnp_dev_status.bus_type = gpnp_device_info[device_count].bus_type;
                pnp_dev_status.device_type = gpnp_device_info[device_count].device_type;
                pnp_dev_status.action = DEVICE_ATTACH;
                pnp_dev_status.device_no = gpnp_device_info[device_count].device_no;
                BTM_PlugableDeviceStatus(&pnp_dev_status);
            }
        }
    }
}
#endif /*ENABLE_BLUETOOTH_SUPPORT*/

STATUS APISetBluetoothNotificationStatus(BOOLEAN status)
{
#ifdef ENABLE_BLUETOOTH_SUPPORT
    SetBluetoothDeviceNotification(status);
#endif
    return OK;
}

/*
 *
 * The attributes of bus_type of global PNP device configuration is reset to BUS_TYPE_ANY
 * and the Device state is updated to PNP_DEVICE_STATE_INITIALIZED. If these two attributes
 * are reset in the function CORENotifyPnPDeviceInfo, the Wifi_interafce_name will not be
 * fetched while disconnecting wifi and power_control of Wifi Interface during unexpected
 * wifi device removal. Hence deferring the resetting of these two attributes.
 * This Reset is invoked after the Wifi_disconnect & wifi_power_Control for deferred Reset
 */
#ifdef WIFI_DEFER_RESET
void WifiResetConfiguration(USHORT device_no)
{
	PNP_DEVICE_INFO_EX *PnPDevInfo = NULL;

	if(GetPnPDeviceSlotToUpdate(&PnPDevInfo, device_no, TRUE) == OK)
	{
		if(PnPDevInfo->bus_type == BUS_TYPE_USB)
		{
			PnPDevInfo->bus_type = BUS_TYPE_ANY;
			SetPnPDeviceState(device_no, PNP_DEVICE_STATE_INITIALIZED);
		}
	}
}
#endif

/*******************************************************************************
 *
 * Function Name : XCAssignAudioDecoder
 * Description   : This function is used to assign the audio decoder for xconnection,
 *.                when audio is disabled audio decoder is set to invalid,
 *                 HDISetDecoderContext will have only a valid video decoder,
 *                 without audio decoder, changing any audio settings will fail.
 *
 * Parameters    : xcon (IN): xconnection
 *                 context_data (IN): actual context data
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
STATUS XCAssignAudioDecoder(XCONNECTION xcon, CONTEXT *context_data)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
#if defined(CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039)|| defined(CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER)
    CONTEXT *default_context = NULL;
#endif /* CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039 & CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER */
    DEVICE_NO audio_decoder = INVALID_DEVICE;
    UBYTE decoder_no;
    UBYTE start_indx;
    UBYTE end_indx;
    DECODER_CONTEXT *dec_context = &context_data->decoder_context;
    HDI_DECODER_CONTEXT hdi_dec_context = {0};

    if (XCGetCoreConnection(xcon, &pcc) == OK)
    {
        if ((pcc->state >= XC_CONFIGURED) && (context_data->decoder_context.audio_decoder_nr[0] == INVALID_DEVICE))
        {
#if defined(CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039)
            /*
             * In BCM 7356 platform the transcoder device cannot be
             * connected to decoder 0.
             * To fix it, following change is done.
             */
            CONTEXT_GetDefaultContext(&default_context);

            if (default_context == context_data)
            {
                /* Physical Decoder 0 is reserved only for Main window. */
                start_indx  = 0;
                end_indx    = 1;
            }
            else
            {
                /* Other xconnections physical decoders other than decoder 0 is reserved. */
                start_indx  = 1;
                end_indx    = xc_num_decoders;
            }
#elif defined(CORE_BCM_7252S_TRANSCODE_RESERVE_DECODER)
            /*
             * In BCM 7252S platform the dual transcoder device should be
             * connected to decoder 2 & 3.
             */
            CONTEXT_GetDefaultContext(&default_context);

            if (default_context == context_data)
            {
                /* Physical Decoder 0 is reserved only for Main window. */
                start_indx  = 0;
                end_indx    = 1;
            }
            else
            {
                /* Other xconnections physical decoders other than decoder 0 is reserved. */
                start_indx  = 2;
                end_indx    = xc_num_decoders;
            }

#else
            start_indx  = 0;
            end_indx    = xc_num_decoders;
#endif /* CORE_BCM_7356_TRANSCODER_QUICK_FIX_CQ1746039 & CORE_BCM_7252S_TRANSCODER_RESERVE_DECODER */

            for (decoder_no=start_indx; decoder_no < end_indx; decoder_no++)
            {
                if ((context_data->component_context.b_audio_allowed == TRUE)
                    && (audio_decoder == INVALID_DEVICE)
                    && (RESOURCE_AVAILABLE == f_av_decoder_matrix[decoder_no][AUDIO_DECODER_INDEX]))
                {
                    audio_decoder = decoder_no;
                    dec_context->audio_decoder_nr[0] = audio_decoder;
                    f_av_decoder_matrix[audio_decoder][AUDIO_DECODER_INDEX] = RESOURCE_ALLOCATED;
                    dec_context->no_audio_decoders = 1;

                    hdi_dec_context.AudioDecoderNr[0] = context_data->decoder_context.audio_decoder_nr[0];
                    hdi_dec_context.VideoDecoderNr[0] = context_data->decoder_context.video_decoder_nr[0];
                    hdi_dec_context.no_audio_decoders = context_data->decoder_context.no_audio_decoders;
                    hdi_dec_context.no_video_decoders = context_data->decoder_context.no_video_decoders;

                    /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
                    /* PURPOSE: Assign current xconn with audio decoder when exit from mosaic iapp */
                    /* Xconnection value in audio and video decoder component are not updated when it is dynamically
                     * disabled and enabled after component configure.So introduced  a new xconnection variable in
                     * context structure to update the current xconnection status when it is enabled using SETDECODERCONTEXT api*/
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_FIX)
                    hdi_dec_context.xconnection = context_data->xconn;
#endif
                    /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */

                    hdi_dec_context.isPrimary = (UBYTE)context_data->b_primary;

                    /*Set Decoder context corrsponding to the xconnection to HDI*/
                    status = HDISetDecoderContext(pcc->pcons->cons_device.dev_no, &hdi_dec_context);
                }
            }
        }
    }

    return status;
}


STATUS XCRemoveAudioDecoder(XCONNECTION xcon, CONTEXT *context_data)
{
    /*
    * As of now Audio Decoder is not released from here.
    * And it is expected to be released when the xconnection is destroyed
    */
    return OK;
}

#ifdef ENABLE_USBCAM_SUPPORT
/*******************************************************************************
 *
 *  Function Name : RESGetUsbCamUnallocatedDemux
 *  Description   : Get the USB CAM unallocatd additional demux
 *  Parameters    : dev_no
 *  Changes       :
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS RESGetUsbCamUnallocatedDemux(DEVICE_NO *dev_no )
{
    STATUS ret_status = NOT_OK;
    USHORT demux_idx = 0;

    (void)XCGetLock();
    for(demux_idx = 0; demux_idx < xc_num_demuxes; demux_idx++)
    {
        if(xc_demuxes[demux_idx].demux_device.dev_state == DEVICE_UNALLOCATED)
        {
            break;
        }
    }

    if((demux_idx != xc_num_demuxes) && ((xc_demuxes[demux_idx].demux_device.dev_capability & DMC_HDPLAYBACK)))
    {
        xc_demuxes[demux_idx].demux_device.dev_state = DEVICE_ALLOCATED;
        *dev_no = demux_idx;
        ret_status = OK;
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RESGetUsbCamUnallocatedDemux"," dev_no = 0x%x", *dev_no));
    }

    (void)XCFreeLock();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RESGetUsbCamUnallocatedDemux","ret_status = 0x%x", ret_status));
    return (ret_status);
}



/*******************************************************************************
 *
 *  Function Name : SetUsbcamPresence
 *  Description   : Setting the USB CAM presence status
 *
 *  Parameters    : Status
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void SetUsbcamPresence(BOOLEAN status)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetUsbcamPresence","status = %d",status));
    f_usbcam_presence = status;
}

/*******************************************************************************
 *
 *  Function Name : CheckUsbCamPresence
 *  Description   : return the staus of USB CAM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Status of USB CAM presence
 *
 ******************************************************************************/
BOOLEAN CheckUsbCamPresence (void)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckUsbCamPresence","f_usbcam_presence = %d",f_usbcam_presence));
    return f_usbcam_presence;
}

/*******************************************************************************
 *
 *  Function Name : CheckUsbDevicePresenceforDVRMediaPlay
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Status of Media Play or USB record
 *
 ******************************************************************************/
static BOOLEAN CheckUsbDevicePresenceforDVRMediaPlay(void)
{
    UBYTE device_count = 0;
    BOOLEAN  ret_value = FALSE;

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV

    for(device_count = 0; device_count < PNP_MAX_NUMBER_OF_MEDIA_DEVICES; device_count++)
    {
        if(true == f_partition_info[device_count].slot_used)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckUsbDevicePresenceforDVRMediaPlay",
                         "device_count = %d, partition_type=%d",device_count,f_partition_info[device_count].partition_type));
            if((f_partition_info[device_count].partition_type == PNP_PARTITION_TYPE_XTV) ||
                (f_partition_info[device_count].partition_type == PNP_PARTITION_TYPE_EXT2) ||
#ifdef FAT32_USB_CHECK_NOT_REQUIRED_DEVELOPMENT
/*
 * This is not checked during development phase as to run the mrs image usb fat is used  ?:
*/
                (f_partition_info[device_count].partition_type == PNP_PARTITION_TYPE_FAT16) ||
                (f_partition_info[device_count].partition_type == PNP_PARTITION_TYPE_FAT32) ||
#endif
                (f_partition_info[device_count].partition_type == PNP_PARTITION_TYPE_EXT3))
            {
               ret_value = TRUE;
               break;
            }
        }
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckUsbDevicePresenceforDVRMediaPlay",
                         "Matching device_count = %d, partition_type=%d ret_value=%d",device_count,
                         f_partition_info[device_count].partition_type,ret_value));
#endif  /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV	 */
    return ret_value;
}

HDI_STATUS ReleaseAllocatedDemuxDeviceNum(XCONNECTION xconnection, DEVICE_NO dev_no)
{
    CORE_CONNECTION *pcc = NULL;
    HDI_STATUS hdi_status = NOT_OK;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReleaseAllocatedDemuxDeviceNum",
                         "xconnection = %d",xconnection));

    (void)XCGetLock();
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if((pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) &&
           (dev_no < xc_num_demuxes) &&
           (xc_demuxes[dev_no].demux_device.dev_state == DEVICE_ALLOCATED))
        {
            xc_demuxes[dev_no].demux_device.dev_state = DEVICE_UNALLOCATED;
            hdi_status = OK;
        }
    }
    (void)XCFreeLock();
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReleseAllocatedDemuxDeviceNum",
                         "xconnection = %d hdi_status =%d",xconnection,hdi_status));
    return hdi_status;
}



/*******************************************************************************
 *
 *  Function Name : ActionHandleUsbCamDetection
 *  Description   : Action taken on USB CAM detection or removal.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *
 ******************************************************************************/
STATUS ActionHandleUsbCamDetection(void * payload)
{
    STATUS status =NOT_OK;
    HDI_STATUS hdi_status = OK;
    SVM_PL_USB_CAM_ATTACH_INFO *CamDeviceInfo = (SVM_PL_USB_CAM_ATTACH_INFO *)payload;
    PL_USB_CAM_EVENT_POST_TO_APP usbcam_payload;
    BOOLEAN usb_dev_status=FALSE;

    usb_dev_status = CheckUsbDevicePresenceforDVRMediaPlay();
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandleUsbCamDetection",
             "CamDeviceInfo->isCAM_detected = %d usb_dev_status=%d",CamDeviceInfo->isCAM_detected,usb_dev_status));

    if(usb_dev_status == FALSE)
    {
        /* The case of USB Media playback or XTFS record not happening.
          */
        if(CamDeviceInfo->isCAM_detected)
       {
            SetUsbcamPresence(TRUE);
            hdi_status= UsbCamInit();
            if(hdi_status != NOT_OK)
           {
                usbcam_payload.device_type = CamDeviceInfo->device_type;
                usbcam_payload.isCAM_detected = CamDeviceInfo->isCAM_detected;
                status = OSQEasyPost((void *)&usbcam_payload, sizeof(PL_USB_CAM_EVENT_POST_TO_APP),
                           APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_USB_CAM_DEVICE_EVENT_PLUGGED);
           }
           else
           {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandleUsbCamDetection","UsbCamInit Failed"));
           }
         }
         else
         {
             SetUsbcamPresence(FALSE);
              hdi_status= UsbCamUnInit();
             if(hdi_status != NOT_OK)
            {
                usbcam_payload.device_type = CamDeviceInfo->device_type;
                usbcam_payload.isCAM_detected = CamDeviceInfo->isCAM_detected;
                status = OSQEasyPost((void *)&usbcam_payload, sizeof(PL_USB_CAM_EVENT_POST_TO_APP),
                            APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_USB_CAM_DEVICE_EVENT_UNPLUGGED);
            }
            else
            {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandleUsbCamDetection","USBCamUnInit Failed"));
            }
         }
    }
    else
    {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandleUsbCamDetection",
                                 "usb_dev_status TRUE USB CAM detection will not be handled"));
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandleUsbCamDetection","status = %d",status));
    return status;
}

#endif /*ENABLE_USBCAM_SUPPORT*/
