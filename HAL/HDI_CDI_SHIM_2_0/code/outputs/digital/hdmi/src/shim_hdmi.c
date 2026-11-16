
/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDMI Client
 *  File Name           :  shim_hdmi.c
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Implementation of HDMI Client Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $Author: sitaramm  $Date:   oct 03 2008 11:00:00  $
 ******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00656712 - NDS- Audio output is not  in Dolby when the STB is connected to AC3 decoder over HDMI - v1.23*/
/*CQ=>ULive00667847 - HDMI/HDCP issues observed in DBS (Clone of 3 CQ's reported in SHIM1.0) v1.24 */
/*CQ=>ULive00667849 - setting aspect ratio during initialization stage v1.24 */
/*CQ ULive00668145 -CLONE of 644147: EPG screen expands in FTI when the box reboots after FTI in 720p(video o/p :HDMI/DVI cable) v1.24*/
/*CQ ULive00675749 => CLONE of 673878: [EVO DBS LIVE]Delay in HDMI o/p after resuming the box from standby v1.27 */
/*CQ=>ULive00677475 =>Porting SHIM2.0 for Indovision project supporting only SD video no HD.*/
/*CQ=>ULive00775725 - Clone of ULive00770846-HD Resolution Setup - A/V mutes for a second on HD output on changing resolution in a specific scenario. - v1.54 */
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
/*CQ=>ULive00796306 - CLONE of 756109: [DBS FR 1284]Video freeze and coloured screens with Yamaha Rx-v765 Receiver (IMS 357410)--v1.70*/
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89 */
/*CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91 */
/*CQ=>ULive00859325 -HDMI 3D Feature Implementation in SHIM2.0 -v1.97*/
/*CQ=>ULive00966125 - 3D feature in SHIM -  invalid capability pass to CORE v2.08 */
/*CQ=>ULive00971961 - Compilation error in projects without HDMI support v2.08 */
/*CQ=>ULive01103343 - - Klocworks Warnings to be removed v2.23 */
/*CQ=>ULive01143941 - CLONE of 972153: HDCP Doesnot work with Non Compliant TV v2.55 */
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63*/
/*CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68*/
/*CQ=>ULive01262065 - No A/V on HDMI Port 2.69 */
/*CQ=>ULive01270764 - EPG is unable to display Link Failed error when it ocurs v2.76*/
/*CQ=>ULive01274378 Changes in parameter name due to header file modification for Panorama v2.81*/
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/*CQ=>ULive01268107 - [CI_0071] After connecting to HDMI 1.4 for 3D service, TV is not switching to 3D mode v2.85 */
/*CQ=>ULive01279234 ->provide the availability of HDCP support of the sink device to CORE 2.90*/
/*CQ=>ULive01284615 - Compilation issue in HDMI module for boxes without HDMI support. v2.95 */
/*CQ=>ULive01280388 - Black Screen shown on all Scrambled Services when the user enters into Diagnostics Screen[HDCP Service tuned in] v2.97_CI_225*/
/*CQ=>ULive01288503 - CLONE of 1285998: Random crash observed when the STB is in passive standby and we try to wake up the box - vCI_256 */
/*CQ=>ULive01464363 - SHIM2.0 changes to support HDMI-CEC [Consumer Electronics Control] - vCI_257 */
/*CQ=>ULive01479280 -Closure of HDMI device before going to passive standby. CI_279*/
/*
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01487786  - reverted back the changes implemented in CI_300
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
CQ=>ULive01505005 - [Phase2] CGMS-A and HDCP are not working properly after coming out to Standby. CI_338
CQ=>ULive01736567-Pink Screen is displayed on HDMI output  CI_367
CQ=>ULive01746980 - Implementation of CDI issue 20 changes CI_382
CQ=>ULive01946190 - Implementation of Changes for HDMI CEC one touch play and key events.CI_455
CQ=>ULive02061761 - Display Welcome Image using drivers CI_476
CQ=>ULive02210192- Genie Tool Support: For HDMI CI_481, Removing warnings CI_482
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_510
CQ=>ULive02248962- 4k resolution Support from SHIM CI_515
CQ=>ULive02312554 - Compilation errors seen on HDMI module for SD only boxes CI_523
CQ=>ULive02255679 - [HDR5-7111] HDCP Error OSD displayed for 2 or 3 sec. after exiting the Application. CI_524
CQ=>ULive02316193 - EEDID parsing for Short Video Descriptor and YCbCr420VDB CI_524_04
CQ=>ULive02378045 - CLONE of 2377954: Parsing issue in EDID - CI_0547
CQ=>ULive02391802 -CLONE of 2387661: Shall provide and interface to turn ON or OFF EEDID preferences for selecting the pixe ... CI_577
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <poll.h>
#include <common.h>
#include <signal.h>
#include <hdmi.h>

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "hdisys.h"

#include "shim_proc_hndlr.h"
#include "shim_debug.h"
#include "shim_digitaloutlet.h"
#include "shim_decoder.h"
#include "hdishim_av.h"
#include "shim_hdmi.h"
#include "shim_blender.h"
#include "shim_output.h"
#include "shim_spdif.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(HDMI_SHIM)
XDEBUG_DEFINE_FILE("shim_hdmi.c", HDMI_SHIM)
static const char *shim_ver = "HDMI_SHIM 2.0";
SHIM_XDebugLog(hdmi,HDMI_SHIM)
#endif
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
#include "shim_panorama.h"
#endif

#ifndef SHIM_HDMI_ASPECT_RATIO_SCAN_INFO
#define SHIM_HDMI_ASPECT_RATIO_SCAN_INFO HDMI_SCANINFO_OVERSCANNED
#endif

#ifdef SHIM_HDMI_SUPPORT

#define SHIM_HDMI_CEC_OPCODE_ROUTING_CHANGE_MIN_MSG_LENGTH (5U)
#define SHIM_HDMI_CEC_OPCODE_MIN_MSG_LENGTH  (3U)

/* the default hdmi resolution shall be 1080I @ 50 Hz */
#ifndef HDMI_RESOLUTION
#define HDMI_RESOLUTION HD_STANDARD_1920x1080_I_50
#endif


#ifndef SHIM_HDCP2_2_PREFERRED_CSM_TYPE
#define SHIM_HDCP2_2_PREFERRED_CSM_TYPE 0

/* CSM type -> 0 => may be transmitted by the HDCP repeater to all HDCP devices
    CSM type -> 1 => must not be transmitted by the HDCP repeater through its HDCP protected interface ports connected to HDCP1.x complaint devices and HDCP 2.0 repeaters */
#endif

#define SHIM_MAP_HDCP_PROTOCOL(x)   ((uint8_t)(x))

#define CDI_TO_SHIM_PIXEL_FORMAT(__pixel__) (((__pixel__) == HDMI_PIXEL_FORMAT_RGB) ? SHIM_HDMI_PIXEL_FORMAT_RGB : (__pixel__))
#define CDI_TO_SHIM_COLOR_DEPTH(__depth__) (__depth__)



/* The following macros are define to parse/cache EEDID blocks according to the EEDID standard
 * Refer EEDID specication for more details
 */

#define SHIM_HDMI_EEDID_VESA_BLOCK        0
#define SHIM_HDMI_EEDID_EXTENSION                   0x7E
#define SHIM_HDMI_EEDID_MANUFACTURER_YEAR_START     1990
#define SHIM_HDMI_EEDID_VENDOR_PRODUCT_ID_OFFSET    0x08
#define SHIM_HDMI_EEDID_MANUFACTURER_ID_SIZE      (2)
#define SHIM_HDMI_EEDID_PRODUCT_ID_SIZE         (2)
#define SHIM_HDMI_EEDID_SERIAL_ID_SIZE          (4)
#define SHIM_HDMI_EEDID_MANUFACTURER_WEEK_SIZE      (1)
#define SHIM_HDMI_EEDID_MANUFACTURER_YEAR_SIZE      (1)
#define SHIM_HDMI_EEDID_VERSION_SIZE        (1)
#define SHIM_HDMI_EEDID_REVISION_SIZE       (1)

#define SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCK_START_OFFSET  0x36
#define SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCKS        0x04
#define SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCK_SIZE      (18)

#define SHIM_HDMI_EEDID_EXT_DATA_BLOCK_COLLECTION       0x04
#define HDMI_VSDB_STRING          "030C00"

/* BCaps register(one byte) - 2-3 - Reserved */
#define SHIM_HDMI_BCAPS_FAST_AUTHENTICATION_BITMASK (0x01)
#define SHIM_HDMI_BCAPS_HDCP_1_1_FEATURES_BITMASK (0x02)
#define SHIM_HDMI_BCAPS_FAST_TRANSFER_BITMASK   (0x10)
#define SHIM_HDMI_BCAPS_READY_KSV_FIFO_BITMASK    (0x20)
#define SHIM_HDMI_BCAPS_HDCP_REPEATER_BITMASK   (0x40)
#define SHIM_HDMI_BCAPS_HDMI_RESERVED_BITMASK   (0x80)

/* BStatus register 13-15 Bits reserved */
#define SHIM_HDMI_BSTATUS_DEVICE_COUNT_BITMASK    (0x007F)
#define SHIM_HDMI_BSTATUS_MAX_DEVS_EXCEEDED_BITMASK (0x0080)
#define SHIM_HDMI_BSTATUS_DEPTH_BITMASK     (0x0700)
#define SHIM_HDMI_BSTATUS_MAX_CASCADE_EXCEEDED_BITMASK  (0x0800)
#define SHIM_HDMI_BSTATUS_HDMI_MODE_BITMASK   (0x1000)


#define MAX_CHECK_LINK_INTEGRITY    4 /* Recover within 16 seconds -> 16/4 = 4 */

/* These defines are used to wake up poll HDMI task



*/

#define SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST           "1"

/* Index value for use by HdmiEventTask to poll for the events*/
#define HDMI_IDX (0)
#define HDMI_FIFO_IDX (1)


#define LOWER_NIBBLE( x ) ((1|2|4|8) & (x))


#define MAX_HDMI_RETRIES 4    /* Max. no.of retries to get HDMI_HDCP BCaps and Status register data*/

#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
#define SHIM_MAX_HDMI_RETRIES MAX_HDMI_RETRIES  /* defines the number of reattempts made for reading BSTATUS / BCAPS register */
#else
#define SHIM_MAX_HDMI_RETRIES 1
#endif
#define NUM_FDS         (2)
#define POLL_TIMEOUT    (-1)

/* These are in units of 0.01 Hz */
#define FREQ_2398               (2398)
#define FREQ_24                 (2400)
#define FREQ_25                 (2500)
#define FREQ_2997               (2997)
#define FREQ_30                 (3000)
#define FREQ_50                 (5000)
#define FREQ_5994               (5994)
#define FREQ_60                 (6000)
#define FREQ_11988               (11988)
#define FREQ_120               (12000)
#define FREQ_100               (10000)
#define FREQ_23976            (23976)
#define FREQ_240                (24000)
#define HDMI_CONNECTION_NONE 0xFF

#define SHIM_HDMI_OPEN    open
#define SHIM_HDMI_CLOSE   close
#define SHIM_HDMI_MALLOC  malloc


#define SHIM_HDMI_MAX_DEVICES 1

#define SHIM_HDMI_DEVICE_0  0

#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
#define SHIM_HDMI_HARDWARE_VERSION    2
#else
#define SHIM_HDMI_HARDWARE_VERSION    1
#endif
/* The nb of retries for Succesfull authentication,
   before posing not authenticated event to CORE */
#define MAX_HDCP_AUTH_FAILURE_RETRIES  4

/* Nb of Retries made to read the EDID */
#define SHIM_MAX_EDID_RETRIES          4

/* The delay introduced between a HOTPLUG event and its propagation to CORE */
#define SHIM_HDMI_SETTLING_TIME        10

#define SHIM_HDMI_HDCP_START_DELAY        10  /* in ticks =100ms*/

#ifdef SHIM_HDCP_AUTHENTICATION_START_DELAY
#define SHIM_HDMI_HDCP_AUTHENTICATION_START_DELAY SHIM_HDCP_AUTHENTICATION_START_DELAY
#else
#define SHIM_HDMI_HDCP_AUTHENTICATION_START_DELAY    (0)
#endif

#define HDMI_CEC_OPCODE_MESSAGE_ABORT (0)

typedef struct VIC_4K_INFORMATION_s
{
    HD_VIDEO_CODE code;
    uint16_t frameRate;
} VIC_4K_INFORMATION_t;

static VIC_4K_INFORMATION_t VideoCodes4K[] = {
    {HD_VID_CODE_3840x2160_P_2398_24_AR16_9,    24},    //  93
    {HD_VID_CODE_3840x2160_P_25_AR16_9,         25},    //  94
    {HD_VID_CODE_3840x2160_P_2997_30_AR16_9,    30},    //  95
    {HD_VID_CODE_3840x2160_P_50_AR16_9,         50},    //  96
    {HD_VID_CODE_3840x2160_P_5994_60_AR16_9,    60},    //  97

    {HD_VID_CODE_4096x2160_P_2398_24_AR256_135, 24},    //  98
    {HD_VID_CODE_4096x2160_P_25_AR256_135,      25},    //  99
    {HD_VID_CODE_4096x2160_P_2997_30_AR256_135, 30},    //  100
    {HD_VID_CODE_4096x2160_P_50_AR256_135,      50},    //  101
    {HD_VID_CODE_4096x2160_P_5994_60_AR256_135, 60},    //  102

    {HD_VID_CODE_3840x2160_P_2398_24_AR64_27,   24},    //  103
    {HD_VID_CODE_3840x2160_P_25_AR64_27,        25},    //  104
    {HD_VID_CODE_3840x2160_P_2997_30_AR64_27,   30},    //  105
    {HD_VID_CODE_3840x2160_P_50_AR64_27,        50},    //  106
    {HD_VID_CODE_3840x2160_P_5994_60_AR64_27,   60}     //  107
};


extern BOOLEAN bInitStatus;
extern bool isgenie;
static SHIM_HDMI_t g_Hdmi[SHIM_HDMI_MAX_DEVICES];
extern DECODER_OUTPUT_CAPABILITY g_SHIM_decOpCaps;
#ifdef SHIM_HDMI_CEC_SUPPORT
SHIM_HDMI_CEC g_hdmicec;
static BOOLEAN f_is_cec_logical_address_set = FALSE;
/* Skip sending HDMI-CEC standby commands during STB bootup. */
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
BOOLEAN skip_cec_cmd_on_bootup = TRUE;
#endif
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
/*
 * Track whether TV has switched to a non-STB active source so FALSE-path OTP
 * handling can skip broadcast commands until STB becomes active again.
 */
static BOOLEAN f_hdmi_cec_tv_active_source_is_not_stb = FALSE;
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
#ifdef SHIM_HDMI_CEC_DIAGNOSTICS
/* Global variable to store HDMI CEC diagnostic information, initialized to 0 */
static HDMI_CEC_DIAG_STORE_INFO g_hdmi_cec_diag_info = {0, 0};

/* Forward declarations for CEC diagnostic helper functions */
static HDMI_CEC_DIAG_OPCODE SHIM_hdmiCEC_MapOpcodeToDiagOpcode(uint8_t opcode);
static HDMI_CEC_DIAG_WRITE_ERROR_STATUS SHIM_hdmiCEC_MapErrnoToDiagStatus(int errno_val);
static void SHIM_hdmiCEC_StoreDiagInfo(uint8_t opcode, int result_code);
#endif /* SHIM_HDMI_CEC_DIAGNOSTICS */
static HDI_STATUS SHIM_HDMICecSetLogicalAddrAndReportPhyAddr(void);
extern OPERATING_MODES f_operatingMode;
HDI_STATUS SHIM_hdmiCECOneTouchPlay(BOOLEAN value);
HDI_STATUS SHIM_hdmiCEC_standby(BOOLEAN val);
HDI_STATUS SHIM_hdmiCEC_set_audio_status(BOOLEAN value, SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_set_menu_status(SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_set_stream_path(SHIM_HDMI_t *pHdmi);
#ifdef SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE
HDI_STATUS SHIM_hdmiCEC_request_active_source(SHIM_HDMI_t *pHdmi);
#endif /* SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE */
HDI_STATUS SHIM_hdmiCEC_give_physical_address(SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_give_power_status(SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_set_deck_status(SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_menu_request( HDMICECRead cec_msgs_read, int i,SHIM_HDMI_t *pHdmi);
HDI_STATUS SHIM_hdmiCEC_handle_key_event(HDMICECRead cec_msgs_read, int i);
HDI_STATUS SHIM_hdmiCEC_reportStandbyKeytoCore(void);
static int cecWriteIoctl(HDMICECMessage *hdmi_cec_message);
HDI_STATUS SHIM_CECSendBroadcastPowerOnCommand(void);
HDI_STATUS SHIM_hdmiCEC_abort_opcode(SHIM_HDMI_t *pHdmi,uint8_t OpAbort);
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
static void SHIM_hdmiCEC_UpdateTvActiveSourceStatus(SHIM_HDMI_t *pHdmi,
                                                          uint8_t opcode,
                                                          HDMICECMessage *pCecMessage);
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */

#endif


extern USHORT g_SHIM_reservedPorts; /*to check HDMI port reserve*/
static int f_HdmiFifoReadFd = -1; /* hdmi_fifo read fd */
static int f_HdmiFifoWriteFd = -1;  /* hdmi_fifo write fd */

unsigned int g_Hdmi_Hdcp_Start_Delay=SHIM_HDMI_HDCP_START_DELAY;

static  ULONG HDMITaskStack[HDMI_TASK_STACK_SIZE/ 4];
extern SHIM_SPDIF_FORMATTER  gSPDIFDevice[];

static HDI_STATUS SHIM_HDMI_WriteFifo (char acHDMI_Fifo_buf[ ]);
static HDI_STATUS SHIM_HDMI_ReadFifo ( char acHDMI_Fifo_buf[ ] );
static int  OpenFifo( char *filename,int *read_fd, int *write_fd);

static HDI_STATUS SHIM_HDMI_IfaceSetup(SHIM_HDMI_t *pHdmi);

static HDI_STATUS SHIM_HDMI_DevInit(SHIM_HDMI_t *pHdmi);

/* APIs to retrieve HDMI Sink Information are following */
static HDI_STATUS SHIM_HDMI_ReqBcaps(SHIM_HDMI_t *pHdmi,int retrycount);
static HDI_STATUS SHIM_HDMI_ReqBStatus(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMI_GetEEDIDBlock(SHIM_HDMI_t *pHdmi, uint32_t uiBlockNo);
static HDI_STATUS SHIM_HDMIParseEedidExtensionBlk(SHIM_HDMI_t *pHdmi, uint32_t uiBlockNo);
static HDI_STATUS SHIM_HDMI_ReadSinkEEDID(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMI_SetResolution(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMI_ReqVideoCode(SHIM_HDMI_t *pHdmi, ASPECT_RATIOS aratio);
static HDI_STATUS SHIM_HDMI_ReqColorimetry(SHIM_HDMI_t *pHdmi);
#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
static HDI_STATUS SHIM_HDMI_Configure(SHIM_HDMI_t *pHdmi, BOOLEAN opMode);
#else
static HDI_STATUS SHIM_HDMI_Configure(SHIM_HDMI_t *pHdmi);
#endif
static void SHIM_GetHDMIPixelFormat_ColourDepthCaps(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_ConfigureVSI(SHIM_HDMI_t *pHdmi,HDI_HDMI_VSI_CONFIG *vsi_config_p);
static void SHIM_ConsolidateEEDIDVideoCodeSupport(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMI_GetPreferredPixelFormat(SHIM_HDMI_t *pHdmi,uint8_t vic,uint8_t *colour_depth,uint8_t *pixel_format);
/* APIs to handle the HDMI HDCP events */
static void SHIM_HDMI_EventHandlerTask(void *pdata);
static void SHIM_GetHDMIDriverColorimetry (SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMI_Start(SHIM_HDMI_t *pHdmi, bool bAuthStart);
static HDI_STATUS SHIM_HDMI_Stop(SHIM_HDMI_t *pHdmi, bool bReatainHDCPEncrytionFlag);

static HDI_STATUS SHIM_HDMI_HDCP_Start(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDCP_Stop(SHIM_HDMI_t *pHdmi);

static HDI_STATUS SHIM_HDMI_SetStandbyModeStatus(SHIM_HDMI_t *pHdmi, bool bStdbyMode);

static void SHIM_HDMI_GetStbHDRCaps( uint8_t* stbHdrCaps);
static void SHIM_HDMI_GetDisplayDeviceHDRCaps( uint8_t* displayHdrCaps);

#ifdef SHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT
HDI_STATUS SHIM_HDMI_GetNumberofDevices (DEVICE_NO *pNum_devices_p);
HDI_STATUS SHIM_HDMI_GetDeviceCapability (DEVICE_NO device_no,
                                          HDI_DEVICE_CAPABILITY *capability_p);
#endif


extern BOOLEAN SHIM_AV_Get_Decoder_Port_Status(AV_PORT port);
extern BOOLEAN SHIM_AV_Get_Port_Reserve_Status(AV_PORT port);

extern HDI_STATUS SHIM_BLENDER_GetHDBlenderID(uint8_t *pHDBlenderId_p);

/* Proc Interface  Registered Handler */
void SHIM_HDMI_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
HDI_STATUS SHIMCloseHDMIDevice(void);

static HDI_STATUS SHIM_HDMIHDCPRestartAuthentication(SHIM_HDMI_t *pHdmi, HDI_HDCP_STATUS HDCPStatus);
static HDI_STATUS SHIM_HDMISetAspectratio(SHIM_HDMI_t *pHdmi);
static void SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_IsHDCPProtocolSupportedByTV(HDISHIM_HDCP_VER hdcp_protocol);
static HDI_STATUS SHIM_SwitchHDCPProtocol (HDISHIM_HDCP_VER hdcp_protocol);
static HDI_STATUS  SHIM_IsAnyHDCPProtocolSupportedByTV(void);
static HDI_STATUS  SHIM_SelectPreferedHDCPProtocol();


static HDI_STATUS Get4KHdmiFormatInfo(HD_VIDEO_CODE code, BOOLEAN *isFourKFormat, uint16_t *frameRate);

#ifdef SPDIF_SUPPORTED
HDI_STATUS SHIM_PostDigitalAudioDelaytoCore(DIGITAL_AUDIO_OUTPUT output);
#endif

static HDI_STATUS SHIMSetTransitionMode(void);

#ifdef SHIM_HDMI_SUPPORTED_SINKS
/* For TV specific Hacks */
#define SHIM_HDMI_MAX_SUPPORTED_SINKS 10
SHIM_HDMI_SINK_INFO_t g_Hdmi_Sink_Info[SHIM_HDMI_MAX_SUPPORTED_SINKS];
#endif


/* The structure provides a mapping between the CDI and HDI enumerations */
typedef struct
{
    uint8_t cdi_value; /* CDI Value */
    uint8_t hdi_value;  /* HDI Value corresponding to the CDI macros */
}hdmi_cdi_hdi_conversion_map;

HDI_STATUS SHIM_HDMI_3D_Ext_Data_Configure (HDI_HDMI_3D_EXT_DATA hdmi_3d_ext_data,uint8_t *vsi_3D_Ext_payload);
HDI_STATUS SHIM_HDMI_3D_VIC_Configure (HDI_HDMI_VIC hdmi_vic,uint8_t *vsi_3D_VIC_payload);
HDI_STATUS SHIM_HDMI_3D_Structure_Configure(HDI_HDMI_3D_EXT_DATA hdmi_3d_structure,uint8_t *vsi_3D_structure_payload);
UBYTE SHIM_ConvertCDIValuestoHDI(uint8_t *cdi_caps,uint32_t nb_caps_items,
                                hdmi_cdi_hdi_conversion_map *cdi_hdi_map,
                                uint32_t nb_cdi_items);

#define SHIM_MAX_NB_EXTENDED_VIDEO_CODES  4
#define SHIM_MAX_NB_3D_STRUCTURES         8
#define SHIM_MAX_NB_3D_EXT_DATA           8

#define MAX_PAYLOAD_BUFFER   150
#define BYTES_PER_PAYLOAD_FIELD 4
/* Mapping of the 3D Ext Data enumerations between CDI-HDI */
static const hdmi_cdi_hdi_conversion_map  a3d_ext_data_map[SHIM_MAX_NB_3D_EXT_DATA] =
{
    {HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00,HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00},
    {HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01,HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01},
    {HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10,HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10},
    {HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11,HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11},
    {HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R,HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R},
    {HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R,HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R},
    {HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R,HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R},
    {HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R,HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R}
};

/* Mapping of the 3D structure enumerations between CDI-HDI */
static const hdmi_cdi_hdi_conversion_map  a3d_structure_map[SHIM_MAX_NB_3D_STRUCTURES] =
{
    {HDMI_3D_STRUCTURE_FRAME_PACKING,HDI_HDMI_3D_STRUCTURE_FRAME_PACKING},
    {HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE,HDI_HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE},
    {HDMI_3D_STRUCTURE_LINE_ALTERNATIVE,HDI_HDMI_3D_STRUCTURE_LINE_ALTERNATIVE},
    {HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL,HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL},
    {HDMI_3D_STRUCTURE_L_DEPTH,HDI_HDMI_3D_STRUCTURE_L_DEPTH},
    {HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH,HDI_HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH},
    {HDMI_3D_STRUCTURE_TOP_AND_BOTTOM,HDI_HDMI_3D_STRUCTURE_TOP_AND_BOTTOM},
    {HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF,HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF}
};

/* Mapping of the 3D extended video enumerations between CDI-HDI */
static const hdmi_cdi_hdi_conversion_map  avideo_code_map[SHIM_MAX_NB_EXTENDED_VIDEO_CODES] =
{
    {SHIM_HDMI_VIC_4Kx2K_30Hz,HDI_HDMI_VIC_4Kx2K_30Hz},
    {SHIM_HDMI_VIC_4Kx2K_25Hz,HDI_HDMI_VIC_4Kx2K_25Hz},
    {SHIM_HDMI_VIC_4Kx2K_24Hz,HDI_HDMI_VIC_4Kx2K_24Hz},
    {SHIM_HDMI_VIC_4Kx2K_24Hz_SMPTE,HDI_HDMI_VIC_4Kx2K_24Hz_SMPTE}
};


#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
    extern OS_EVENT *power_sem;
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#ifdef SHIM_HDMI_CEC_SUPPORT

#ifdef SHIM_HDMI_CEC_DIAGNOSTICS
/* Function to map raw CEC opcode value to diagnostic opcode enum */
static HDMI_CEC_DIAG_OPCODE SHIM_hdmiCEC_MapOpcodeToDiagOpcode(uint8_t opcode)
{
    HDMI_CEC_DIAG_OPCODE diag_opcode = HDMI_CEC_DIAG_OPCODE_NONE;

    switch(opcode)
    {
        case HDMI_CEC_OPCODE_INACTIVE_SOURCE:
            diag_opcode = HDMI_CEC_DIAG_OPCODE_INACTIVE_SOURCE;
            break;
        case HDMI_CEC_OPCODE_STANDBY:
            diag_opcode = HDMI_CEC_DIAG_OPCODE_STANDBY;
            break;
        case HDMI_CEC_OPCODE_IMAGE_VIEW_ON:
            diag_opcode = HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON;
            break;
        case HDMI_CEC_OPCODE_ACTIVE_SOURCE:
            diag_opcode = HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE;
            break;
        default:
            diag_opcode = HDMI_CEC_DIAG_OPCODE_NONE;
            break;
    }
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "MapOpcodeToDiagOpcode: input opcode=0x%02X, output diag_opcode=%d", opcode, diag_opcode);
    return diag_opcode;
}

/* Function to map errno value to diagnostic write status enum */
static HDMI_CEC_DIAG_WRITE_ERROR_STATUS SHIM_hdmiCEC_MapErrnoToDiagStatus(int errno_val)
{
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE;

    if(errno_val == 0)
    {
        write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE;
    }
    else if(errno_val == ETIMEDOUT)
    {
        write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT;
    }
    else if(errno_val == EHOSTUNREACH)
    {
        write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE;
    }
    else
    {
        write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_UNKNOWN;
    }
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "MapErrnoToDiagStatus: input errno_val=%d, output write_status=%d", errno_val, write_status);
    return write_status;
}

/* Function to store CEC write result for opcodes used in CEC Standby and CEC OneTouchPlay Usecase */
static void SHIM_hdmiCEC_StoreDiagInfo(uint8_t opcode, int result_code)
{
    HDMI_CEC_DIAG_OPCODE opcode_type = HDMI_CEC_DIAG_OPCODE_NONE;
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS write_status = HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE;
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "StoreDiagInfo: input opcode=0x%02X, result_code=%d", opcode, result_code);
    opcode_type = SHIM_hdmiCEC_MapOpcodeToDiagOpcode(opcode);

    /* Only track opcodes used in SHIM_hdmiCECOneTouchPlay function */
    if(opcode_type != HDMI_CEC_DIAG_OPCODE_NONE)
    {
        write_status = SHIM_hdmiCEC_MapErrnoToDiagStatus(result_code);

        /* Store the opcode and status type */
        g_hdmi_cec_diag_info.cec_diag_opcode = opcode_type;
        g_hdmi_cec_diag_info.cec_diag_write_status = write_status;

        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "StoreDiagInfo: stored opcode=0x%02X, opcode_type=%d, errno=%d, write_error_status=%d",
                 opcode, opcode_type, result_code, write_status);
    }
}

#endif /* SHIM_HDMI_CEC_DIAGNOSTICS */

    /* first 4 bits: initiator */
    /* last 4 bits: destination */

HDI_STATUS SHIM_hdmiCECOneTouchPlay(BOOLEAN value)
{
    HDI_STATUS status=NOT_OK;
    SHIM_HDMI_t *pHdmi=NULL;
    pHdmi = &g_Hdmi[0];
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "value is %d", value);
    if(g_hdmicec.oneTouchPlay && g_hdmicec.cecEnable)
    {
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
    if(f_is_cec_logical_address_set == FALSE)
    {
        SHIM_HDMICecSetLogicalAddrAndReportPhyAddr();
        f_is_cec_logical_address_set = TRUE;
    }
#endif
    switch(value)
    {
        case TRUE:
        {
            HDMICECMessage hdmi_cec_message;
            int rv;

            /* first 4 bits: initiator */
            hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
            /* last 4 bits: destination */
            hdmi_cec_message.header += 0u;


            hdmi_cec_message.messageLength = 0U;
            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_IMAGE_VIEW_ON;

            /*
            (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength],
            pHdmi->cec_src_physical_addr,
            sizeof(pHdmi->cec_src_physical_addr));
            hdmi_cec_message.messageLength += (uint8_t)sizeof(pHdmi->cec_src_physical_addr);
            */

            hdmi_cec_message.messageLength *= 8;

            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reporting IMAGE_VIEW_ON ");

            rv = cecWriteIoctl(&hdmi_cec_message);
            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_WRITE failed ");
            }
            else
            {
                status = OK;
            }

        }

        if (g_hdmicec.user_one_touch_play_enable)
        {
            HDMICECMessage hdmi_cec_message;
            int rv;
            /* first 4 bits: initiator */
            hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
            /* last 4 bits: destination */
            hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;

            hdmi_cec_message.messageLength = 0U;
            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_ACTIVE_SOURCE;

            (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength],
            pHdmi->cec_src_physical_addr,
            sizeof(pHdmi->cec_src_physical_addr));
            hdmi_cec_message.messageLength += (uint8_t)sizeof(pHdmi->cec_src_physical_addr);

            hdmi_cec_message.messageLength *= 8;

            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reporting ACTIVE SOURCE ");
            rv = cecWriteIoctl(&hdmi_cec_message);
            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_WRITE failed ");
            }
            else
            {
                status = OK;
            }
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
            /*
             * TRUE-path one touch play sends IMAGE_VIEW_ON and ACTIVE_SOURCE flow;
             * clear routing-change suppression state so later FALSE-path requests
             * can send INACTIVE_SOURCE/STANDBY from a clean state.
             */
            f_hdmi_cec_tv_active_source_is_not_stb = FALSE;
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                     "ACTIVE_SOURCE skipped: user_one_touch_play_enable disabled");
        }
        break;
        case FALSE:
            if (g_hdmicec.user_one_touch_play_enable)
            {
                HDMICECMessage hdmi_cec_message;
                int rv;
                /* first 4 bits: initiator */
                hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
                /* last 4 bits: destination */
                hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;

                hdmi_cec_message.messageLength = 0U;
                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_INACTIVE_SOURCE;

                (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength],
                pHdmi->cec_src_physical_addr,
                sizeof(pHdmi->cec_src_physical_addr));
                hdmi_cec_message.messageLength += (uint8_t)sizeof(pHdmi->cec_src_physical_addr);

                hdmi_cec_message.messageLength *= 8;

                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reporting INACTIVE SOURCE ");
                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_WRITE failed ");
                }
                else
                {
                    status = OK;
                }
            }
            else
            {
                HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                         "INACTIVE_SOURCE skipped: user_one_touch_play_enable disabled");
            }

#ifdef SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
            if (f_hdmi_cec_tv_active_source_is_not_stb == TRUE)
            {
                HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                         "Skip INACTIVE_SOURCE/STANDBY: TV active source is not STB");
                status = OK;
                break;
            }
            else
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
            {
                HDMICECMessage hdmi_cec_message;
                int rv;
                /* first 4 bits: initiator */
                hdmi_cec_message.header =
                    (uint8_t)(pHdmi->cec_logical_address << 4);
                /* last 4 bits: destination (broadcast) */
                hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;

                hdmi_cec_message.messageLength = 0U;
                hdmi_cec_message.message[
                    hdmi_cec_message.messageLength++] =
                    HDMI_CEC_OPCODE_STANDBY;

                hdmi_cec_message.messageLength *= 8;

                HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                    "Reporting STANDBY ");
                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                        " HDMI_CEC_WRITE failed ");
                    status = NOT_OK;
                }
                else
                {
                    status = OK;
                }
            }
#endif /* SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE */
            break;

        default:
            break;
        }
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," oneTouchPlay feature note enabled");
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}
HDI_STATUS SHIM_hdmiCEC_reportStandbyKeytoCore(void)
{
    HDI_STATUS status = OK;
#ifndef SHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY
    OS_STATUS   os_status;
    ULONG       hdiKey=HDI_EV_IR_KEY_STANDBY;
    ULONG       *pPayload=NULL;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "");
    pPayload = &hdiKey;
    os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
    if(os_status != OK)
    {
        status = NOT_OK;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfuly posted the StandBy Key to core");
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
#endif /* SHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY */
    return status;
}

HDI_STATUS SHIM_hdmiCEC_standby(BOOLEAN val)
{
    HDI_STATUS status =NOT_OK;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "val is %d", val);

    if (!g_hdmicec.user_cec_enable)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                 "CEC standby skipped: user policy disabled");
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
        return status;
    }

    if( g_hdmicec.cecEnable)
    {
        switch(val)
        {
            case TRUE:
                SHIM_hdmiCECOneTouchPlay(FALSE);
                break;
            case FALSE:
                SHIM_hdmiCECOneTouchPlay(TRUE);
                break;
            default:
                break;
        }

    }
    else
    {
        /*It will be called when TV is in standby and communication between STB and TV has not started
         Sends STB power on command to turn on the TV when HDMI hotplug happens */
        if(val == FALSE)
        {
            SHIM_CECSendBroadcastPowerOnCommand();
        }
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"standBy feature not enabled");
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}

HDI_STATUS SHIM_CECSendBroadcastPowerOnCommand(void)
{
    SHIM_HDMI_t *pHdmi=NULL;
    pHdmi = &g_Hdmi[0];
    HDMICECMessage hdmi_cec_message;
    int rv;
    HDI_STATUS status = OK;
    pHdmi->cec_logical_address = 3u;
    {
        uint8_t         logicalAddress = pHdmi->cec_logical_address & 0xF;
        HDMICECLogicalAddresses cecLogicalAddress_cdi = { 1, &logicalAddress };

        // Set the CEC logical address
        rv = ioctl (pHdmi->fd, HDMI_CEC_SET_LOGICAL_ADDRESSES, &cecLogicalAddress_cdi);
        if (rv < 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_WRITE_EX failed ");
        }
    }


    /* first 4 bits: initiator */
    hdmi_cec_message.header = (uint8_t)(3 << 4);
    /* last 4 bits: destination */
    hdmi_cec_message.header += 0u;

    hdmi_cec_message.messageLength = 0U;
    hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_IMAGE_VIEW_ON;

    hdmi_cec_message.messageLength *= 8;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reporting IMAGE_VIEW_ON ");

    rv = cecWriteIoctl(&hdmi_cec_message);
    if (rv < 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_WRITE failed rv=0x%x");
    }
    else
    {
        status = OK;
    }
}


HDI_STATUS SHIM_hdmiCEC_set_audio_status(BOOLEAN value, SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status = OK;
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"value is %d", value);
    if( g_hdmicec.cecEnable)
    {
        switch(value)
        {
            case TRUE:
                hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
                hdmi_cec_message.header += 0u;
                hdmi_cec_message.messageLength = 0U;
                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_SET_SYSTEM_AUDIO_MODE;
                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_AUDIO_MODE_ON;
                hdmi_cec_message.messageLength *= 8;
                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
                    status = NOT_OK;
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
                }
                break;
            default:
                break;
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}
HDI_STATUS SHIM_hdmiCEC_set_menu_status(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status =OK;
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if( g_hdmicec.cecEnable)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Sending MENU Status  ");
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += 0u;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_SET_MENU_STATUS;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_DEVICE_MENU_ACTIVE;
        hdmi_cec_message.messageLength *= 8;
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
            status = NOT_OK;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}
HDI_STATUS SHIM_hdmiCEC_set_stream_path(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status = OK;
#ifndef SHIM_HDMI_CEC_DISABLE_STREAM_PATH
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if( g_hdmicec.cecEnable)
    {
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_ACTIVE_SOURCE;
        (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength],
        pHdmi->cec_src_physical_addr,
        sizeof(pHdmi->cec_src_physical_addr));
        hdmi_cec_message.messageLength += (uint8_t)sizeof(pHdmi->cec_src_physical_addr);
        hdmi_cec_message.messageLength *= 8;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SETTING STREAM PATH");
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            status = NOT_OK;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
#endif /* SHIM_HDMI_CEC_DISABLE_STREAM_PATH */
    return status;
}
#ifdef SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE
HDI_STATUS SHIM_hdmiCEC_request_active_source(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status = OK;
    HDMICECMessage hdmi_cec_message = {0};
    int rv = 0;
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "");
    if (g_hdmicec.cecEnable && g_hdmicec.user_one_touch_play_enable)
    {
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] =
            HDMI_CEC_OPCODE_ACTIVE_SOURCE;
        (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength],
            pHdmi->cec_src_physical_addr,
            sizeof(pHdmi->cec_src_physical_addr));
        hdmi_cec_message.messageLength +=
            (uint8_t)sizeof(pHdmi->cec_src_physical_addr);
        hdmi_cec_message.messageLength *= 8;
        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                 "REQUEST_ACTIVE_SOURCE: sending ACTIVE_SOURCE");
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            status = NOT_OK;
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                     " Error in HDMI_CEC_WRITE , errno = %d, (%s)",
                     errno, strerror(errno));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                     " HDMI_CEC_WRITE success ");
            status = OK;
        }
    }
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "");
    return status;
}
#endif /* SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE */
HDI_STATUS SHIM_hdmiCEC_give_physical_address(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status = OK;
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if( g_hdmicec.cecEnable)
    {
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += HDMI_CEC_OPCODE_BROADCAST;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_REPORT_PHYSICAL_ADDRESS;
        (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength], pHdmi->cec_src_physical_addr, (2 * sizeof(uint8_t)));
        hdmi_cec_message.messageLength += (2 * (uint8_t)sizeof(uint8_t));
        hdmi_cec_message.message[hdmi_cec_message.messageLength] = 3u;
        hdmi_cec_message.messageLength++;
        hdmi_cec_message.messageLength *= 8;
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            if (errno == ETIMEDOUT)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," got ETIMEDOUT ");
                sleep(1);
                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    status = NOT_OK;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d ", errno);
                }
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}

/* This function contains opcode <Feature Abort > which is used as a response to indicate that the device(here TV)
   does not support the requested message type or it can’t execute it at the present time */
HDI_STATUS SHIM_hdmiCEC_abort_opcode(SHIM_HDMI_t *pHdmi,uint8_t OpAbort)
{
    HDI_STATUS status = OK;
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if( g_hdmicec.cecEnable)
    {
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += 0u;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_FEATURE_ABORT;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = OpAbort;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_MESSAGE_ABORT;
        hdmi_cec_message.messageLength *= 8;
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            if (errno == ETIMEDOUT)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," got ETIMEDOUT ");
                sleep(1);
                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    status = NOT_OK;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d ", errno);
                }
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}
HDI_STATUS SHIM_hdmiCEC_give_power_status(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status = OK;
    HDMICECMessage hdmi_cec_message;
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if( g_hdmicec.cecEnable)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Got Give Power Status event ");
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        hdmi_cec_message.header += 0u;
        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_REPORT_POWER_STATUS;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_POWER_STATUS_ON;
        hdmi_cec_message.messageLength *= 8;
        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            status = NOT_OK;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}
HDI_STATUS SHIM_hdmiCEC_set_deck_status(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status =OK;
        /*sendingDECK STATUS */
    int rv=0;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(g_hdmicec.cecEnable)
    {
        HDMICECMessage hdmi_cec_message;
        /* first 4 bits: initiator */

        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        /* last 4 bits: destination */
        hdmi_cec_message.header += 0u;

        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_DECK_STATUS;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = 0x01U;
        hdmi_cec_message.messageLength *= 8;



        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));

        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;

}

HDI_STATUS SHIM_hdmiCEC_menu_request( HDMICECRead cec_msgs_read, int i,SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS status =OK;
    HDMICECMessage hdmi_cec_message;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(g_hdmicec.cecEnable)
    {

        int rv=0;


        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Got MENU Request  status requested is 0x%x",cec_msgs_read.messages[i].message[1]);

        /* first 4 bits: initiator */
        if(cec_msgs_read.messages[i].message[1]==HDMI_CEC_MENU_STATUS_ACTIVE || cec_msgs_read.messages[i].message[1]==HDMI_CEC_MENU_STATUS_QUERY)
        {
            hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
            /* last 4 bits: destination */
            hdmi_cec_message.header += 0u;


            hdmi_cec_message.messageLength = 0U;

            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_MENU_STATUS;
            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_MENU_STATUS_ACTIVE;
            hdmi_cec_message.messageLength *= 8;

            rv = cecWriteIoctl(&hdmi_cec_message);
            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
                status = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
            }
        }
        else if (cec_msgs_read.messages[i].message[1]==HDMI_CEC_MENU_STATUS_INACTIVE)
        {
            hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
            /* last 4 bits: destination */
            hdmi_cec_message.header += 0u;


            hdmi_cec_message.messageLength = 0U;

            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_MENU_STATUS;
            hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_MENU_STATUS_ACTIVE;
            hdmi_cec_message.messageLength *= 8;

            rv = cecWriteIoctl(&hdmi_cec_message);
            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
                 status = NOT_OK;

            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
            }
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}

HDI_STATUS SHIM_hdmiCEC_handle_key_event(HDMICECRead cec_msgs_read, int i)
{
    HDI_STATUS status = OK;
    OS_STATUS   os_status;
    ULONG       hdiKey=HDI_EV_IR_KEY_ZERO;
    ULONG       *pPayload=NULL;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"[Key Pressed is 0x%x ]",cec_msgs_read.messages[i].message[1]);
    if( g_hdmicec.keyEvent&&g_hdmicec.cecEnable)
    {
        switch(cec_msgs_read.messages[i].message[1])
        {
            case 0x20:
                hdiKey=HDI_EV_IR_KEY_ZERO;
                break;

            case 0x21:
                hdiKey=HDI_EV_IR_KEY_ONE;
                break;

            case 0x22:
                hdiKey=HDI_EV_IR_KEY_TWO;
                break;

            case 0x23:
                hdiKey=HDI_EV_IR_KEY_THREE;
                break;

            case 0x24:
                hdiKey=HDI_EV_IR_KEY_FOUR;
                break;

            case 0x25:
                hdiKey=HDI_EV_IR_KEY_FIVE;
                break;

            case 0x26:
                hdiKey=HDI_EV_IR_KEY_SIX;
                break;

            case 0x27:
                hdiKey=HDI_EV_IR_KEY_SEVEN;
                break;

            case 0x28:
                hdiKey=HDI_EV_IR_KEY_EIGHT;
                break;

            case 0x29:
                hdiKey=HDI_EV_IR_KEY_NINE;
                break;

            case 0x30:
                hdiKey=    HDI_EV_IR_KEY_CHAN_UP;
                break;

            case 0x31:
                hdiKey=    HDI_EV_IR_KEY_CHAN_DN;
                break;

            case 0x32:
                hdiKey=    HDI_EV_IR_KEY_PREV_CHAN;
                break;

            case 0x00:
                hdiKey=     HDI_EV_IR_KEY_SELECT;
                break;

            case 0x01:
                hdiKey=  HDI_EV_IR_KEY_UP;
                break;

            case 0x02:
                hdiKey=   HDI_EV_IR_KEY_DOWN;
                break;

            case 0x03:
                hdiKey=    HDI_EV_IR_KEY_LEFT;
                break;

            case 0x04:
                hdiKey=HDI_EV_IR_KEY_RIGHT;
                break;

            case 0x0D:
                hdiKey=HDI_EV_IR_KEY_CANCEL;
                break;

            case 0x44:
                hdiKey= HDI_EV_IR_KEY_PLAY;
                break;

            case 0x45:
                hdiKey= HDI_EV_IR_KEY_STOP;
                break;

            case 0x46:
                hdiKey= HDI_EV_IR_KEY_PAUSE;
                break;

            case 0x47:
                hdiKey= HDI_EV_IR_KEY_RECORD;
                break;

            case 0x48:
                hdiKey= HDI_EV_IR_KEY_REWIND;
                break;

            case 0x49:
            hdiKey= HDI_EV_IR_KEY_FASTFORWARD;
                break;

            case 0x71:
            hdiKey= HDI_EV_IR_KEY_RED;
                break;

            case 0x72:
            hdiKey= HDI_EV_IR_KEY_GREEN;
                break;

            case 0x73:
            hdiKey= HDI_EV_IR_KEY_YELLOW;
                break;


            case 0x74:
                hdiKey= HDI_EV_IR_KEY_BLUE;
                break;

            case 0x09:
                hdiKey= HDI_EV_IR_KEY_SELECT;
                break;

            case 0x0A:
                hdiKey= HDI_EV_IR_KEY_SELECT;
                break;

            case 0x0B:
                hdiKey= HDI_EV_IR_KEY_GUIDE;
                break;

            case 0x53:
                hdiKey=HDI_EV_IR_KEY_GUIDE;
                break;

            default:
                status = NOT_OK;
                break;
        }
        pPayload = &hdiKey;
        os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
            status = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"hdiKey is 0x%x",hdiKey);
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return status;
}

#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
/******************************************************************************
 * Function    :  SHIM_hdmiCEC_UpdateTvActiveSourceStatus
 * Description :  Update TV active-source tracking state based on incoming CEC
 *           routing/stream-path opcodes to decide standby suppression path.
 * Inputs      :  pHdmi       ->  pointer to HDMI device context
 *                opcode      ->  CEC opcode received from TV
 *                pCecMessage ->  pointer to CEC message payload
 * Ouputs      :  None
 * Returns     :  None
 ******************************************************************************/
static void SHIM_hdmiCEC_UpdateTvActiveSourceStatus(SHIM_HDMI_t *pHdmi,
                                                          uint8_t opcode,
                                                          HDMICECMessage *pCecMessage)
{
    /* ROUTING_CHANGE (0x80): Sent by TV when switching HDMI inputs.
     * Message format: [header][opcode][old_addr_MSB][old_addr_LSB][new_addr_MSB][new_addr_LSB]
     * Bytes [3:4] contain new physical address where TV is routing to.
     * Compare with STB's physical address to determine if STB is the new active source. */
    if (opcode == HDMI_CEC_OPCODE_ROUTING_CHANGE)
    {
        if (pCecMessage->messageLength ==
            SHIM_HDMI_CEC_OPCODE_ROUTING_CHANGE_MIN_MSG_LENGTH)
        {
            f_hdmi_cec_tv_active_source_is_not_stb =
                (BOOLEAN)!((pHdmi->cec_src_physical_addr[0] ==
                    pCecMessage->message[3]) &&
                    (pHdmi->cec_src_physical_addr[1] ==
                    pCecMessage->message[4]));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_WARNING,
                     "Ignore ROUTING_CHANGE with invalid payload length=%u",
                     pCecMessage->messageLength);
        }
    }
    /* SET_STREAM_PATH (0x86): Broadcast when TV routes to a physical address.
     * Message format: [header][opcode][phys_addr_MSB][phys_addr_LSB]
     * Bytes [1:2] contain the physical address being routed to.
     * Compare with STB's physical address to determine if another device took over. */
    else if (opcode == HDMI_CEC_OPCODE_SET_STREAM_PATH)
    {
        if (pCecMessage->messageLength ==
            SHIM_HDMI_CEC_OPCODE_MIN_MSG_LENGTH)
        {
            f_hdmi_cec_tv_active_source_is_not_stb =
                (BOOLEAN)!((pHdmi->cec_src_physical_addr[0] ==
                    pCecMessage->message[1]) &&
                    (pHdmi->cec_src_physical_addr[1] ==
                    pCecMessage->message[2]));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_WARNING,
                     "Ignore opcode 0x%x with invalid payload length=%u",
                     opcode,
                     pCecMessage->messageLength);
        }
    }

    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
             "opcode 0x%x, tv_active_source_not_stb=%d", opcode,
             f_hdmi_cec_tv_active_source_is_not_stb);
}
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */

static HDI_STATUS SHIM_HDMICecSetLogicalAddrAndReportPhyAddr(void)
{
    SHIM_HDMI_t *pHdmi = &g_Hdmi[0];
    int rv = 0;
    HDI_STATUS retVal=OK;

    if (g_hdmicec.cecEnable != TRUE)
    {
        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                    "CEC not enabled, skipping set logical address");
        retVal = NOT_OK;
        return retVal;
    }

    if (!(pHdmi->status.attached && pHdmi->status.powered && pHdmi->edidRetrieval))
    {
        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                 "CEC skipped: HDMI not attached/powered/edidRetriveal returning error");
        retVal = NOT_OK;
        return retVal;
    }

    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
             " CEC ==> physical address detected: %x.%x.%x.%x ",
             ((pHdmi->cec_src_physical_addr[0] & 0xF0u) >> 4),
             (pHdmi->cec_src_physical_addr[0] & 0x0Fu),
             ((pHdmi->cec_src_physical_addr[1] & 0xF0u) >> 4),
             (pHdmi->cec_src_physical_addr[1] & 0x0Fu));

    {
        HDMICECMessage hdmi_cec_message;
        (void)memset(hdmi_cec_message.message, 0, sizeof(hdmi_cec_message.message));

        hdmi_cec_message.messageLength = 0u;
        /* first 4 bits: initiator */
        hdmi_cec_message.header = (uint8_t)(3u << 4);
        /* last 4 bits: destination */
        hdmi_cec_message.header += 3u;

        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                 " Negotiating logical address success   hdmi_cec_message.header  is 0x%x",
                 hdmi_cec_message.header);

        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            if (errno == ETIMEDOUT)
            {
                HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, " got ETIMEDOUT ");
            }
            pHdmi->cec_logical_address = 3u;
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                     " Error in HDMI_CEC_WRITE , errno = %d, (%s)",
                     errno, strerror(errno));
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " HDMI_CEC_WRITE success ");
        }
    }

    pHdmi->cec_logical_address = 3u;
    {
        uint8_t logicalAddress = pHdmi->cec_logical_address & 0xF;
        HDMICECLogicalAddresses cecLogicalAddress_cdi = { 1, &logicalAddress };

        /* Set the CEC logical address */
        rv = ioctl(pHdmi->fd, HDMI_CEC_SET_LOGICAL_ADDRESSES, &cecLogicalAddress_cdi);
        if (rv < 0)
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                     " HDMI_CEC_SET_LOGICAL_ADDRESSES() failed ");
            retVal = NOT_OK;
        }
    }
    /* Report Physical Address*/
    {
        HDMICECMessage hdmi_cec_message;
        /* first 4 bits: initiator */
        hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
        /* last 4 bits: destination */
        hdmi_cec_message.header += 0x0FU;

        hdmi_cec_message.messageLength = 0U;
        hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_REPORT_PHYSICAL_ADDRESS;

        (void)memcpy(&hdmi_cec_message.message[hdmi_cec_message.messageLength], pHdmi->cec_src_physical_addr, (2 * sizeof(uint8_t)));
        hdmi_cec_message.messageLength += (2 * (uint8_t)sizeof(uint8_t));

        /* device type: tuner */
        hdmi_cec_message.message[hdmi_cec_message.messageLength] = 3u;
        hdmi_cec_message.messageLength++;

        hdmi_cec_message.messageLength *= 8;

        rv = cecWriteIoctl(&hdmi_cec_message);
        if (rv < 0)
        {
            if (errno == ETIMEDOUT)
            {
                HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, " got ETIMEDOUT ");
                sleep(1);

                rv = cecWriteIoctl(&hdmi_cec_message);
                if (rv < 0)
                {
                    HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                             " Error in HDMI_CEC_WRITE , errno = %d ", errno);
                    retVal = NOT_OK;
                }
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " HDMI_CEC_WRITE success ");
        }
    }

    return retVal;
}

#ifdef SHIM_HDMI_L1_TEST
/*
 * SHIM_hdmi_TestSetupCEC - Test-only helper to configure HDMI device
 * features for L1 unit tests.  Allows tests to set the CEC feature
 * bits on g_Hdmi[0] without requiring a full HDMI initialisation.
 * Only compiled when SHIM_HDMI_L1_TEST is defined.
 */
void SHIM_hdmi_TestSetupCEC(uint32_t features)
{
    g_Hdmi[SHIM_HDMI_DEVICE_0].features = features;
}

/*
 * SHIM_hdmi_TestSetupStreamPathCEC - Test-only helper to initialise the
 * CEC source address fields in g_Hdmi[0] used by
 * SHIM_hdmiCEC_set_stream_path.  Only compiled when SHIM_HDMI_L1_TEST
 * is defined.
 */
void SHIM_hdmi_TestSetupStreamPathCEC(uint8_t logical_addr,
                                       uint8_t phys_addr_byte0,
                                       uint8_t phys_addr_byte1)
{
    g_Hdmi[SHIM_HDMI_DEVICE_0].cec_logical_address      = logical_addr;
    g_Hdmi[SHIM_HDMI_DEVICE_0].cec_src_physical_addr[0] = phys_addr_byte0;
    g_Hdmi[SHIM_HDMI_DEVICE_0].cec_src_physical_addr[1] = phys_addr_byte1;
}

/*
 * SHIM_hdmiCEC_set_stream_path_L1Test - Thin wrapper that calls
 * SHIM_hdmiCEC_set_stream_path with a pointer to the internal
 * g_Hdmi[0] device.  Avoids exposing SHIM_HDMI_t to the test
 * layer.  Only compiled when SHIM_HDMI_L1_TEST is defined.
 */
HDI_STATUS SHIM_hdmiCEC_set_stream_path_L1Test(void)
{
    return SHIM_hdmiCEC_set_stream_path(&g_Hdmi[SHIM_HDMI_DEVICE_0]);
}

/*
 * SHIM_hdmiCEC_request_active_source_L1Test - Thin wrapper that calls
 * SHIM_hdmiCEC_request_active_source with a pointer to the internal
 * g_Hdmi[0] device.  Avoids exposing SHIM_HDMI_t to the test
 * layer.  Only compiled when both SHIM_HDMI_L1_TEST and
 * SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE are defined.
 */
#ifdef SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE
HDI_STATUS SHIM_hdmiCEC_request_active_source_L1Test(void)
{
    return SHIM_hdmiCEC_request_active_source(&g_Hdmi[SHIM_HDMI_DEVICE_0]);
}
#endif /* SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE */

void SHIM_hdmi_TestSetTvActiveSourceNotStb(BOOLEAN value)
{
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
    f_hdmi_cec_tv_active_source_is_not_stb = value;
#else
    (void)value;
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
}

void SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(uint8_t opcode,
                                                    uint8_t message_length,
                                                    uint8_t new_path_msb,
                                                    uint8_t new_path_lsb,
                                                    uint8_t active_path_msb,
                                                    uint8_t active_path_lsb)
{
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
    HDMICECMessage cec_message;

    (void)memset(&cec_message, '\0', sizeof(cec_message));
    cec_message.messageLength = message_length;
    cec_message.message[1] = new_path_msb;
    cec_message.message[2] = new_path_lsb;
    cec_message.message[3] = active_path_msb;
    cec_message.message[4] = active_path_lsb;

    SHIM_hdmiCEC_UpdateTvActiveSourceStatus(
        &g_Hdmi[SHIM_HDMI_DEVICE_0], opcode, &cec_message);
#else
    (void)opcode;
    (void)message_length;
    (void)new_path_msb;
    (void)new_path_lsb;
    (void)active_path_msb;
    (void)active_path_lsb;
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
}

BOOLEAN SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(void)
{
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
    return f_hdmi_cec_tv_active_source_is_not_stb;
#else
    return FALSE;
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
}

void SHIM_hdmi_TestSetRunningState(BOOLEAN running)
{
    g_Hdmi[SHIM_HDMI_DEVICE_0].running = running;
}

void SHIM_hdmi_TestSetConnectionState(BOOLEAN powered, BOOLEAN attached)
{
    g_Hdmi[SHIM_HDMI_DEVICE_0].status.powered = powered;
    g_Hdmi[SHIM_HDMI_DEVICE_0].status.attached = attached;
}

void SHIM_hdmi_TestSetReadyState(void)
{
    g_Hdmi[SHIM_HDMI_DEVICE_0].hdmi_state = HDMI_READY;
}

HDI_STATUS SHIM_hdmi_TestHandleBootupStandbyCec(void)
{
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
    HDI_STATUS status = OK;
    if (!skip_cec_cmd_on_bootup)
    {
        status = SHIM_hdmiCEC_standby(TRUE);
    }
    skip_cec_cmd_on_bootup = FALSE;
    return status;
#else
    return SHIM_hdmiCEC_standby(TRUE);
#endif /* SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP */
}
#endif /* SHIM_HDMI_L1_TEST */

#endif /*SHIM_HDMI_CEC_SUPPORT*/

HDI_STATUS HDISHIM_HDMICEC_Control(HDISHIM_HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                                   BOOLEAN hdmi_cec_control_state)
{
    HDI_STATUS status = NOT_OK;

#ifdef SHIM_HDMI_CEC_SUPPORT
    HDMI_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY,
             "HDISHIM_HDMICEC_Control: type=%d state=%d",
             hdmi_cec_control_type, hdmi_cec_control_state);

    switch (hdmi_cec_control_type)
    {
        case SHIM_HDMI_CEC_ENABLE:
            g_hdmicec.user_cec_enable = hdmi_cec_control_state;
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                     "user_cec_enable=%d (HW cecEnable=%d)",
                     g_hdmicec.user_cec_enable, g_hdmicec.cecEnable);
            if(g_hdmicec.user_cec_enable == TRUE)
            {
                if(f_is_cec_logical_address_set == FALSE)
                {
                    SHIM_HDMICecSetLogicalAddrAndReportPhyAddr();
                    f_is_cec_logical_address_set = TRUE;
                }
            }
            status = OK;
            break;

        case SHIM_HDMI_CEC_ONE_TOUCH_ENABLE:
            g_hdmicec.user_one_touch_play_enable = hdmi_cec_control_state;
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                     "user_one_touch_play_enable=%d",
                     g_hdmicec.user_one_touch_play_enable);
            status = OK;
            break;

        case SHIM_HDMI_CEC_UNDEFINED:
        default:
            HDMI_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                     "HDISHIM_HDMICEC_Control: invalid control type %d",
                     hdmi_cec_control_type);
            break;
    }

    HDMI_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT,
             "returning %d", status);
#else
    (void)hdmi_cec_control_type;
    (void)hdmi_cec_control_state;
    /* CEC control is unavailable when SHIM_HDMI_CEC_SUPPORT is not enabled. */
#endif  /* SHIM_HDMI_CEC_SUPPORT */

    return status;
}

/******************************************************************************
 * Function:      SHIMCloseHDMIDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the HDMI device.
 ******************************************************************************/

HDI_STATUS SHIMCloseHDMIDevice(void)
{

    HDI_STATUS usRetVal=OK;

#ifdef    SHIM_CONFIG_POWER_HELPER_SUPPORT
    UBYTE err;
#endif /*SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT*/
   /* Wake up the poll. To stop polling on the FD */
    SHIM_HDMI_WriteFifo(SHIM_POLL_SUSPEND);

#ifdef    SHIM_CONFIG_POWER_HELPER_SUPPORT
    OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
        return NOT_OK;
    }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
    usRetVal = HDMI_CLOSE(g_Hdmi[0].fd);
    if(usRetVal != 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close HDMI Device ");
        usRetVal = NOT_OK;

    }
    else
    {
        g_Hdmi[0].fd = -1;
        g_Hdmi[0].presence = FALSE;
        g_Hdmi[0].hdmi_state = HDMI_CLOSED;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED HDMI Device Successfully");
    }

    return usRetVal;
}
#if defined(ENABLE_HDMI_MONITOR_MODE) && defined(SHIM_HDMI_SUPPORT)
/******************************************************************************
 * Function:      SHIMDetachHDMIDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Detach the HDMI device.
 ******************************************************************************/
HDI_STATUS SHIMDetachHDMIDevice(void)
{
    HDI_STATUS usRetVal=OK;
    HDMIDetachSource detachments = {0};
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Entry..");
    SHIM_HDMI_t *pHdmi=NULL;
    UBYTE os_err;

    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
    if(os_err != OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
        usRetVal=NOT_OK;
        return usRetVal;
    }

    if (pHdmi->hdmi_state <= HDMI_OPENED)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Detach called in wrong state");
        usRetVal=NOT_OK;
        return usRetVal;
    }

    usRetVal = HDMI_IOCTL (g_Hdmi[0].fd, HDMI_SET_MODE, HDMI_DEVICE_MODE_MONITOR);
    if(usRetVal < 0)
    {
       HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_MODE Failed usRetVal = %d\n",usRetVal);
       usRetVal = NOT_OK;
    }
    else
    {
        g_Hdmi[0].hdmi_state = HDMI_MONITOR;

        /* Wake up the poll. To stop polling on the FD */
        SHIM_HDMI_WriteFifo(SHIM_POLL_SUSPEND);

        detachments.blenderId = g_Hdmi[0].attachments.blenderId;
        detachments.spdifFormatterId = g_Hdmi[0].attachments.spdifFormatterId;

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disconnecting hdmi to blender %d and spdif %d",detachments.blenderId,detachments.spdifFormatterId);

        usRetVal = HDMI_IOCTL (g_Hdmi[0].fd, HDMI_DETACH_SOURCE, &detachments);
        if(usRetVal != 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Detach HDMI Device ");
            usRetVal = NOT_OK;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Detach HDMI Device Successfully");
        }
    }

    OSSemPost(pHdmi->pSem);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Exit usRetVal = %d\n",usRetVal);
    return usRetVal;
}

static HDI_STATUS SHIMSetTransitionMode(void)

{
    HDI_STATUS usRetVal=OK;
    SHIM_HDMI_t *pHdmi=NULL;
    int rv=-1;
    uint8_t changed = FALSE;
    uint8_t hotplugStatus = FALSE;
    bool bAuthStart = FALSE;
    HDI_PL_HDMI_DVI_HOTPLUG_XT hdmiStatusPl;
    OS_STATUS osStatus = OS_NO_ERR;
#ifdef SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD
    ULONG hdrSupport = HDMI_HDR_SIGNALLING_NONE;
    uint8_t stbHdrCaps = 0;
#endif /* SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD */


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Entry..");

    pHdmi = &g_Hdmi[0];

    rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_SETTINGS_CHANGED, &changed);
    if (rv < 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_SETTINGS_CHANGED IOCTL Failed rv = %d errno %d \n",rv,errno);
        usRetVal = NOT_OK;
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"settings changed flag = %d \n",changed);

        if (changed == FALSE)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No settings Changed during MONITOR mode");

            /*
                There is no change in settings like Resolution or
                VideoCode or Hotplug status when in MONITOR mode.
                Enable Active mode and move to AV_RUNNING state
            */

            rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_MODE, HDMI_DEVICE_MODE_ACTIVE);

            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_MODE to Active mode Failed rv = %d errno %d \n",rv,errno);
                usRetVal = NOT_OK;
            }
            else
            {
                SHIM_HDMI_WriteFifo(SHIM_POLL_RE_START);

                pHdmi->hdmi_state = HDMI_AV_RUNNING;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_MODE Active mode Success usRetVal = %d\n",usRetVal);
            }
        }
        else
        {
            /*
                There is change in settings like Resolution or
                VideoCode or Hotplug status when in MONITOR mode.
                Enable Transitioning mode and check the connection status
            */

            rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_MODE, HDMI_DEVICE_MODE_TRANSITIONING);
            if (rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_MODE to Transition mode Failed rv = %d errno %d \n", rv, errno);
                usRetVal = NOT_OK;
            }
            else
            {
                pHdmi->hdmi_state = HDMI_TRANSITIONING;
                pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;

                rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_HOTPLUG_OCCURRED, &hotplugStatus);
                if (rv < 0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_HOTPLUG_OCCURRED Failed rv = %d errno %d \n", rv, errno);
                    usRetVal = NOT_OK;
                }
                else
                {
                    rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
                    if (rv < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed  and rv =%x", rv);
                        usRetVal = NOT_OK;
                    }
                    else
                    {
                        /* Wake up the poll. To restart polling on the FD */
                        SHIM_HDMI_WriteFifo(SHIM_POLL_RE_START);
                        if (!(pHdmi->status.powered && pHdmi->status.attached))
                        {
                            pHdmi->hdmi_state = HDMI_ATTACHED;
                            pHdmi->presence = FALSE;
                            pHdmi->running = FALSE;

                            if (hotplugStatus == HDMI_DEVICE_HOTPLUG_OCCURRED)
                            {

                                /*  Currently decoder num not used in core
                                    If core uses this in future, proper decoder number to be passed */
                                hdmiStatusPl.decoder=DEC_0;
                                hdmiStatusPl.port=HDMI;
                                hdmiStatusPl.hotplug = FALSE;

                                osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                     &hdmiStatusPl, sizeof(hdmiStatusPl));

                                if (osStatus != OS_NO_ERR)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                    usRetVal = NOT_OK;
                                }
                            }
                        }
                        else
                        {
                            pHdmi->hdmi_state = HDMI_READY;
                            pHdmi->presence = TRUE;
                            pHdmi->running = FALSE;

                            if (hotplugStatus == HDMI_DEVICE_HOTPLUG_OCCURRED)
                            {
                                pHdmi->hdmi_post_hotplug = false; /* making it false here as proper hotplug has come from driver. */
                                pHdmi->bRxHDCPSupport = false;
                                pHdmi->LinkIntegrityCount = 0;
                                pHdmi->bstatusRetrieval = FALSE;
                                pHdmi->bcapsRetrieval = FALSE;
                                pHdmi->bSCDC_present = false;

                                pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                                pHdmi->hdcp_failed = FALSE;
                                pHdmi->hdcp2version_reg = 0;
                                pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;

                                /*  Currently decoder num not used in core
                                    If core uses this in future, proper decoder number to be passed */
                                hdmiStatusPl.decoder=DEC_0;
                                hdmiStatusPl.port=HDMI;
                                hdmiStatusPl.hotplug = TRUE;

                                osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                     &hdmiStatusPl, sizeof(hdmiStatusPl));

                                if (osStatus != OS_NO_ERR)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                    usRetVal = NOT_OK;
                                }
                            }
                            else
                            {
                                /*
                                    Reduced the 250 msec delay to 50 msec to fix IPDTH-21380
                                    Still possible that delay may get introduced anywhere in
                                    Device_Acquir flow.In case any side effect this delay to
                                    be reverted back to 250msec
                                */

                                OSTimeDly(5);

                                usRetVal = SHIM_HDMI_SetResolution(pHdmi);
                                if (usRetVal != OK)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SetResolution failed");
                                }

                                /*As per Project requirement the default HDR Mode will be configured*/
#ifdef SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD
                                SHIM_HDMI_GetStbHDRCaps(&stbHdrCaps);

                                /*Only if HDMI_FEATURE_HDR_SIGNALLING is supported this ioctl can be called*/
                                if ( stbHdrCaps == HDR_SUPPORTED)
                                {
                                    hdrSupport = SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD;
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD = %d\n",SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD);

                                    HDISHIM_ConfigureHDRSignalling(-1,&hdrSupport);
                                }
#endif/*SHIM_CONFIG_DEFAULT_HDR_MODE_FOR_OSD*/
                                OSTimeDly(2); /* Revisit and remove if is not needed */

                                /*
                                      If hdcp auth had been requested before launching app,
                                      it is good to initiate the auth request here
                                */
                                bAuthStart = pHdmi->hdcp_requested;

                                usRetVal = SHIM_HDMI_Start(pHdmi,bAuthStart);
                                if (usRetVal != OK)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Start failed");
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Exit usRetVal = %d\n",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function:      SHIMAttachHDMIDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Attach the HDMI device
 ******************************************************************************/
HDI_STATUS SHIMAttachHDMIDevice(void)
{
    HDI_STATUS usRetVal=OK;
    HDMIAttachSource attachments = {0};
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Entry..");

    attachments.blenderId = g_Hdmi[0].attachments.blenderId;
    attachments.spdifFormatterId = g_Hdmi[0].attachments.spdifFormatterId;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"connecting hdmi to blender %d and spdif %d",attachments.blenderId,attachments.spdifFormatterId);

    usRetVal = HDMI_IOCTL (g_Hdmi[0].fd, HDMI_ATTACH_SOURCE,&attachments);
    if(usRetVal != 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Attach HDMI Device ");
        usRetVal = NOT_OK;
    }
    else
    {
        usRetVal = SHIMSetTransitionMode();
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Exit usRetVal = %d\n",usRetVal);
    return usRetVal;
}
#endif

/******************************************************************************
 * Function    :  SHIM_HDMI_Init
 * Description :  This API initialize the HDMI Device
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_Init(void)
{
    HDI_STATUS usRetVal=OK;
    uint8_t uiDevCnt;
    PROC_REGISTRY p = {"Hdmi", SHIM_HDMI_proc_read_handler,DEFAULT_PROC_BUFFER};
    int iRetVal;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Register with the proc interface an handler to the HDMI device */
    iRetVal = proc_register_hndlr(&p);
    if(iRetVal !=0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Register HDMI device Proc Handler ");
    }

    /* Intializing HDMI device global data structure (s) */
    for(uiDevCnt=0;uiDevCnt < SHIM_HDMI_MAX_DEVICES;uiDevCnt++)
    {
        usRetVal = SHIM_HDMI_DevInit(&g_Hdmi[uiDevCnt]);
        if(usRetVal  != OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Initialize HDMI device number %u and  returned value = %u",uiDevCnt,usRetVal);
            usRetVal = NOT_OK;
            break;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Initialized HDMI device number %u Successfully",uiDevCnt);
        }
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_DevInit
 * Description :  This API initialize specific HDMI Device Instance
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_DevInit(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal=OK;
    int i = 0;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Intializing specific HDMI device global data structure parameters */
    pHdmi->fd = -1;
    pHdmi->f_hdmiFd = -1;
    pHdmi->presence = false;
    pHdmi->running = false;
    pHdmi->hdcpEnabled = false;
    pHdmi->bcapsRetrieval = false;
    pHdmi->bstatusRetrieval = false;
    pHdmi->edidRetrieval = false;
    pHdmi->edid_audioSupport = false;
    pHdmi->bSCDC_present = false;
#ifdef SHIM_HDMI_STANDBY_SUPPORTED
    pHdmi->hdmi_standby = false;
    pHdmi->isHDMIStopped = false;
#endif
    pHdmi->HDTV_AC3Support =false;
    pHdmi->bRxHDCPSupport = false;
    pHdmi->edid_interface = DVI_DIGITAL_INTERFACE;
    pHdmi->bcaps_protocol = HDMI_PROTOCOL_HDMI;
    pHdmi->protocol = HDMI_PROTOCOL_HDMI;
    pHdmi->hdcp_state = HDCP_NONE;
    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
    pHdmi->resolution.vertical = MAX_HD_RESOLUTION_HEIGHT;
    pHdmi->resolution.horizontal = MAX_HD_RESOLUTION_WIDTH;
    pHdmi->scan_mode = INTERLACED;
#if (HDMI_RESOLUTION==HD_STANDARD_1920x1080_I_5994)
    pHdmi->resolution.scan_rate = FREQ_5994;
    pHdmi->video_code = HD_VID_CODE_1920x1080_I_5994_60_AR16_9;
#else
    pHdmi->resolution.scan_rate = FREQ_50;
    pHdmi->video_code = HD_VID_CODE_1920x1080_I_50_AR16_9;
#endif
    pHdmi->pixelFormat = HDMI_PIXEL_FORMAT_RGB;
    pHdmi->colorimetry.colorimetry = HDMI_COLORIMETRY_ITU_709;
    pHdmi->hdmi_version = HDMI_SPEC_HDMI_1_1;
    pHdmi->hdcp_version = HDMI_SPEC_HDCP_1_0;
    pHdmi->hdcp_enc_signal = HDCP_ENCRYPTION_OESS;
    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
    pHdmi->hdcp_failed = false;
    pHdmi->hdcp_requested = FALSE;
    pHdmi->aspect_ratio = AR16_9;
    pHdmi->hdmi_state=HDMI_CLOSED;
    pHdmi->eedid_preference = TRUE;
    pHdmi->hdcp2version_reg = 0;
    pHdmi->curr_hdcp_protocol= HDISHIM_HDCP_NOT_SUPPORTED;
    pHdmi->hdcp_order_version = 0;
    pHdmi->curr_hdcp_order_version = 0;

    /* Enabling the HDCP protocol with higher version for authentication on startup */
#ifdef SHIM_CONFIG_ENABLE_HDCP_VER_2_2
    pHdmi->hdcp_protocol_list_mw[0] = HDISHIM_HDCP_VER_2_2;
    pHdmi->hdcp_protocol_list_mw[1] = HDISHIM_HDCP_VER_1_X;
#else
    pHdmi->hdcp_protocol_list_mw[0] = HDISHIM_HDCP_VER_1_X;
    pHdmi->hdcp_protocol_list_mw[1] = HDISHIM_HDCP_NOT_SUPPORTED;
#endif
    pHdmi->hdcp_protocol_list_mw[2] = HDISHIM_HDCP_NOT_SUPPORTED;
    pHdmi->hdmi_post_hotplug = false;

#ifdef SHIM_HDMI_CEC_SUPPORT
    pHdmi->cec_src_physical_addr[0] = -1;
    pHdmi->cec_src_physical_addr[1] = -1;
    g_hdmicec.cecEnable         = FALSE;
    g_hdmicec.keyEvent          = FALSE;
    g_hdmicec.oneTouchPlay   = FALSE;
    g_hdmicec.standBy           = FALSE;
    g_hdmicec.user_cec_enable   = TRUE;  /* default ON until Engine overrides */
    g_hdmicec.user_one_touch_play_enable = TRUE; /* default ON until Engine overrides */
#endif /* SHIM_HDMI_CEC_SUPPORT */
    SHIM_HDMI_STATE_TIME_STAMP(pHdmi,pHdmi->hdmi_state);

    pHdmi->pSem=OSSemCreate(1);
    if(pHdmi->pSem==NULL)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create semaphore");
        usRetVal=NOT_OK;
    }

    pHdmi->phdmiStbySem = OSSemCreate(1);
    if(pHdmi->phdmiStbySem==NULL)
    {
       HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create HDMI standby mode status semaphore");
       usRetVal=NOT_OK;
    }

   HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
   return usRetVal;
}


/******************************************************************************
 * Function    :  OpenFifo
 * Description :  This API setup the HDMI Fifo
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  0 on Success
 *      -1 on Failure
 ******************************************************************************/

static int  OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int iRetVal=-1;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "Entering OpenFifo function");

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "filename = %s", filename);
    iRetVal = mkfifo((char *)filename, S_IRWXU);
    *read_fd    = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd   = open((char*)filename, O_WRONLY);
    unlink((char*)filename);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT, "Status:%d",iRetVal);
    return (iRetVal);
}



static HDI_STATUS SHIM_HDMI_ReadFifo ( char acHDMI_Fifo_buf[ ] )
{
    int iRetVal = -1;
    HDI_STATUS usRetVal=NOT_OK;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    iRetVal = read (f_HdmiFifoReadFd, acHDMI_Fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

    if (iRetVal > 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes read, Data: [%s]", iRetVal, acHDMI_Fifo_buf);
        usRetVal=OK;
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return usRetVal;
}


static HDI_STATUS SHIM_HDMI_WriteFifo (char HDMI_Fifo_buf[])
{
    int iRetVal = -1;
    HDI_STATUS usRetVal=NOT_OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    iRetVal = write (f_HdmiFifoWriteFd, HDMI_Fifo_buf, strlen(HDMI_Fifo_buf));

    if (iRetVal > 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%d bytes written, Data: < %s >", iRetVal, HDMI_Fifo_buf);
        usRetVal=OK;
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_Setup
 * Description :  This API setup the HDMI device
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_Setup(void)
{
    HDI_STATUS usRetVal=OK;
    uint8_t uiDevCnt;
    UBYTE os_err;
    int iRetVal;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Setup the HDMI device interfaces and Create Task to Handle HDMI events */
    for(uiDevCnt=0;uiDevCnt < SHIM_HDMI_MAX_DEVICES;uiDevCnt++)
    {

        /*  DIGITAL_OUTPUT_0"hdmi" for Single Instance HDMI */
        /* Revist the following to address multiple HDMI Instances (hdmi0 and hdmi1) */

        sprintf(g_Hdmi[uiDevCnt].name, "%s", HDMI_DEVICE);
        usRetVal = SHIM_HDMI_IfaceSetup(&g_Hdmi[uiDevCnt]);
        if(usRetVal  != OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Setup HDMI Interface for device number :%u and  returned value = %u",uiDevCnt,usRetVal);
            usRetVal = NOT_OK;
            break;
        }
    }

    if(usRetVal  != OK)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Setup HDMI Interface and  returned value = %u",usRetVal);
        usRetVal = NOT_OK;
    }
    else
    {
        if( ( -1 == f_HdmiFifoReadFd ) &&     ( -1 == f_HdmiFifoWriteFd ) )
        {
            /* Create a fifo. This fifo is used for the communication of test information to the thread which performs the test*/
            if((iRetVal=OpenFifo("/fifo/hdmi_fifo", &f_HdmiFifoReadFd,&f_HdmiFifoWriteFd))==-1)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create FIFO hdmi_fifo, Error message :: %s (errno = %d) ",strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                /* HDMI Task to handle HDMI events generated  */
                if((os_err = (UBYTE)OSAddTask(SHIM_HDMI_EventHandlerTask, HDMI_TASK_PRIORITY, HDMITaskStack, HDMI_TASK_STACK_SIZE)) != OS_NO_ERR)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't create HIM_HDMI_EventHandlerTask and os_err = %d", os_err);
                    usRetVal= NOT_OK;
                }
            }
        }
        else
        {
#if defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined(SHIM_STANDBY_HDMI_CLOSE_SUPPORT) || defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)

           HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Wake up the HDMI poll");
           SHIM_HDMI_WriteFifo(SHIM_POLL_RE_START);

           /* In both Passive standby and normal standby HDMI open/close is done by MW and so HOTPLUG notification might be missed by
            * MW if driver sends early, or due to driver issue notification might not be sent, so SHIM can check the connection status
            * and post notification to CORE
            * Note: Similar handling should be done for App Switching scenario, when HDMI hotplug has happened in App mode
            *       Currently simulating HOTPLUG for one (the only existing) HDMI port.
            *       TODO Handle multiple HDMI ports requirement.
            */
           g_Hdmi[SHIM_HDMI_DEVICE_0].hdmi_post_hotplug = true;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        }
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}

static void SHIM_GetHDMIDriverColorimetry (SHIM_HDMI_t *pHdmi)
{
    if (pHdmi->features & HDMI_FEATURE_EXTENDED_COLORIMETRY)
    {
        pHdmi->drv_xtd_colorimetry |= (SHIM_HDMI_COLORIMETRY_XVCC601 | SHIM_HDMI_COLORIMETRY_XVCC709);
    }
    if (pHdmi->features & HDMI_FEATURE_EXTENDED_COLORIMETRY_BT2020CYCC)
    {
        pHdmi->drv_xtd_colorimetry |= SHIM_HDMI_COLORIMETRY_BT2020CYCC;
    }
    if (pHdmi->features & HDMI_FEATURE_EXTENDED_COLORIMETRY_BT2020YCC)
    {
        pHdmi->drv_xtd_colorimetry |= SHIM_HDMI_COLORIMETRY_BT2020YCC;
    }
}
static void SHIM_GetHDMIPixelFormat_ColourDepthCaps(SHIM_HDMI_t *pHdmi)
{
    uint16_t idx = 0,k=0;
    int32_t ret_val = 0;
    HDMIColourDepthCapabilities colour_depth_caps;
    uint8_t pixel_formats[] = {HDMI_PIXEL_FORMAT_RGB,
                               HDMI_PIXEL_FORMAT_YCbCr422,
                               HDMI_PIXEL_FORMAT_YCbCr444,
                               HDMI_PIXEL_FORMAT_YCbCr420};
    uint8_t shim_pix_format_values [] = {SHIM_HDMI_PIXEL_FORMAT_RGB, /* Its used since RGB bitmask is 0 */
                                HDMI_PIXEL_FORMAT_YCbCr422,
                               HDMI_PIXEL_FORMAT_YCbCr444,
                               HDMI_PIXEL_FORMAT_YCbCr420};
    uint32_t feature_mask[] = {HDMI_FEATURE_PIXEL_FORMAT_RGB,
                               HDMI_FEATURE_PIXEL_FORMAT_YCbCr422,
                               HDMI_FEATURE_PIXEL_FORMAT_YCbCr444,
                               HDMI_FEATURE_PIXEL_FORMAT_YCbCr420};

    for (idx = 0;idx<pHdmi->numvideoCodes;idx++)
    {
        colour_depth_caps.videoCode = pHdmi->hdmi_videoCaps.videoCodes[idx];

        for (k=0;k<4;k++)
        {
            if (pHdmi->features & feature_mask[k])
            {
                colour_depth_caps.pixelFormat = pixel_formats[k];
                ret_val = HDMI_IOCTL(pHdmi->fd,HDMI_GET_COLOUR_DEPTH_CAPS,&colour_depth_caps);

                if (ret_val <0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_COLOUR_DEPTH_CAPS failed, errno = %d",errno);
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," VIC : %d PixFormat : %#x bitsPerComponent : %#x",
                                            colour_depth_caps.videoCode,colour_depth_caps.pixelFormat,colour_depth_caps.bitsPerComponent);
                    if (colour_depth_caps.bitsPerComponent & HDMI_COLOUR_DEPTH_8)
                    {
                        pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit8PixFmts |= shim_pix_format_values[k];
                    }
                    if (colour_depth_caps.bitsPerComponent & HDMI_COLOUR_DEPTH_10)
                    {
                        pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit10PixFmts |= shim_pix_format_values[k];
                    }
                    if (colour_depth_caps.bitsPerComponent & HDMI_COLOUR_DEPTH_12)
                    {
                        pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit12PixFmts |= shim_pix_format_values[k];
                    }
                    if (colour_depth_caps.bitsPerComponent & HDMI_COLOUR_DEPTH_16)
                    {
                        pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit16PixFmts |= shim_pix_format_values[k];
                    }


                }

            }
        }/*for (k=0;k<4;k++) */

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Driver caps : Pixel formats supported for VIC[%d] bit-8 [%#x] bit-10[%#x] bit-12[%#x] bit-16[%#x]",      colour_depth_caps.videoCode,
            pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit8PixFmts,pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit10PixFmts,
            pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit12PixFmts,pHdmi->drv_pixelformats[colour_depth_caps.videoCode].bit16PixFmts);
    }
}

/******************************************************************************
 * Function    :  SHIM_HDMI_IfaceSetup
 * Description :  This API is used to get the capabilities of the  HDMI device and attach it appropriately
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_IfaceSetup(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS  usRetVal = OK;
    uint32_t    version;
    uint8_t     numBlenderConnections = 0;
    uint8_t     numSPDIFConnections = 0;
    int rv,i;
    int idx=0;
    bool isVersionSupported=TRUE;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

        /* open HDMI device for interaction */

        if(pHdmi->fd != -1)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI already opened");
            usRetVal = NOT_OK;
            break;
        }

        if((pHdmi->fd = SHIM_HDMI_OPEN(pHdmi->name, flags)) == -1)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't open %s Device, Error message :: %s (errno = %d)", pHdmi->name,strerror(errno),errno);
            usRetVal = NOT_OK;
            break;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device opened successfully");
            pHdmi->hdmi_state=HDMI_OPENED;
            SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
        }

        /* Retrieving the device extended capabilities version */
        if ( NULL == pHdmi->caps.capability )
        {
            if((rv=HDMI_IOCTL(pHdmi->fd,HDMI_GET_CAPS_EX_VERSIONS,&version))==-1)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CAPS_EX_VERSIONS failed, Error message :: %s (errno =%d)",strerror(errno),errno);
                usRetVal=NOT_OK;
                break;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Extended Capabilities version  :%d is successfully retrieved ",version);
            }

            switch(version)
            {
                case HDMI_CAP_V0:
                    /* Retriving the device  extended capabilities for V0 version*/
                    pHdmi->caps.version = HDMI_CAP_V0;
                    pHdmi->caps.capabilitySize = sizeof(HDMICapsV0);
                    pHdmi->caps.capability = malloc(sizeof(HDMICapsV0));
                    break;

                case HDMI_CAP_V1:
                    /* Retriving the  device  extended capabilities for V1 version*/
                    pHdmi->caps.version = HDMI_CAP_V1;
                    pHdmi->caps.capabilitySize = sizeof(HDMICapsV1);
                    pHdmi->caps.capability = malloc(sizeof(HDMICapsV1));
                    break;
                case HDMI_CAP_V2:
                    pHdmi->caps.version = HDMI_CAP_V2;
                    pHdmi->caps.capabilitySize = sizeof(HDMICapsV2);
                    pHdmi->caps.capability = malloc(sizeof(HDMICapsV2));
                    break;

                default:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"HDMI_CAP_V0 or HDMI_CAP_V1 not supported,supported version=%d",version);
                    isVersionSupported=FALSE;
                    break;
            }
            if(!isVersionSupported)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI Versions not supported");
                break;
            }
            if(pHdmi->caps.capability == NULL)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Could not allocate memory, malloc failed ");
                usRetVal=NOT_OK;
                break;
            }

            rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CAPS_EX, &pHdmi->caps);
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CAPS_EX ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                usRetVal = NOT_OK;
                break;
            }
            else
            {
                if(version == HDMI_CAP_V2)
                {
                    pHdmi->features = ((HDMICapsV2*)(pHdmi->caps.capability))->features;
                    pHdmi->hdmi_version = ((HDMICapsV2*)(pHdmi->caps.capability))->hdmiVersion;
                    pHdmi->hdcp_version = ((HDMICapsV2*)(pHdmi->caps.capability))->hdcpVersion;
                    numBlenderConnections=((HDMICapsV2*)(pHdmi->caps.capability))->numBlenderConnections;
                    numSPDIFConnections=((HDMICapsV2*)(pHdmi->caps.capability))->numSPDIFConnections;
                    pHdmi->numvideoCodes=((HDMICapsV2*)(pHdmi->caps.capability))->numVideoCodes;
                    pHdmi->numExtendedvideoCodes=((HDMICapsV2*)(pHdmi->caps.capability))->numExtendedVideoCodes;
                    pHdmi->num3DStructures=((HDMICapsV2*)(pHdmi->caps.capability))->num3DStructures;
                    pHdmi->num3DExts=((HDMICapsV2*)(pHdmi->caps.capability))->num3DExts;

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities = {\n HDMI Version =%d, \n HDCP Version =%d, \n  feature=0x%x,",
                                                               pHdmi->hdmi_version,pHdmi->hdcp_version, pHdmi->features);
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities Contd ... \n  numvideoCodes=%d,\n numExtendedvideoCodes=%d,\n num3DStructures=%d, \
                                                               ",pHdmi->numvideoCodes,pHdmi->numExtendedvideoCodes,pHdmi->num3DStructures);
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities Contd ... num3DExts=%d,\n numBlenderConnections=%u,\n numspdifconnections=%u }",
                                                               pHdmi->num3DExts,numBlenderConnections ,numSPDIFConnections);

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities Contd ... numCECAddressMax=%d }",((HDMICapsV2*)(pHdmi->caps.capability))->numCECAddressesMax);
                }
                else if(version & HDMI_CAP_V0)
                {
                    pHdmi->features = ((HDMICapsV0*)(pHdmi->caps.capability))->features;
                    pHdmi->hdmi_version = ((HDMICapsV0*)(pHdmi->caps.capability))->hdmiVersion;
                    pHdmi->hdcp_version = ((HDMICapsV0*)(pHdmi->caps.capability))->hdcpVersion;
                    numBlenderConnections=((HDMICapsV0*)(pHdmi->caps.capability))->numBlenderConnections;
                    numSPDIFConnections=((HDMICapsV0*)(pHdmi->caps.capability))->numSPDIFConnections;

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities = {\n HDMI Version =%d, \n HDCP Version =%d, \n  feature=%u,\n  \
                                                               numBlenderConnections=%u,\n numspdifconnections=%u }",pHdmi->hdmi_version, pHdmi->hdcp_version,
                                                               pHdmi->features,numBlenderConnections ,numSPDIFConnections);
                }
                else if(version == HDMI_CAP_V1)
                {
                    pHdmi->features = ((HDMICapsV1*)(pHdmi->caps.capability))->features;
                    pHdmi->hdmi_version = ((HDMICapsV1*)(pHdmi->caps.capability))->hdmiVersion;
                    pHdmi->hdcp_version = ((HDMICapsV1*)(pHdmi->caps.capability))->hdcpVersion;
                    numBlenderConnections=((HDMICapsV1*)(pHdmi->caps.capability))->numBlenderConnections;
                    numSPDIFConnections=((HDMICapsV1*)(pHdmi->caps.capability))->numSPDIFConnections;
                    pHdmi->numvideoCodes=((HDMICapsV1*)(pHdmi->caps.capability))->numVideoCodes;
                    pHdmi->numExtendedvideoCodes=((HDMICapsV1*)(pHdmi->caps.capability))->numExtendedVideoCodes;
                    pHdmi->num3DStructures=((HDMICapsV1*)(pHdmi->caps.capability))->num3DStructures;
                    pHdmi->num3DExts=((HDMICapsV1*)(pHdmi->caps.capability))->num3DExts;

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities = {\n HDMI Version =%d, \n HDCP Version =%d, \n  feature=0x%x,",
                                                               pHdmi->hdmi_version,pHdmi->hdcp_version, pHdmi->features);
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities Contd ... \n  numvideoCodes=%d,\n numExtendedvideoCodes=%d,\n num3DStructures=%d, \
                                                               ",pHdmi->numvideoCodes,pHdmi->numExtendedvideoCodes,pHdmi->num3DStructures);
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI capabilities Contd ... num3DExts=%d,\n numBlenderConnections=%u,\n numspdifconnections=%u }",
                                                               pHdmi->num3DExts,numBlenderConnections ,numSPDIFConnections);
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Unknown version %d ",version);
                    usRetVal = NOT_OK;
                    break;
                }
                /*updating the parameters to get HDMI video capabilities*/
                pHdmi->hdmi_videoCaps.numVideoCodes=pHdmi->numvideoCodes;
                pHdmi->hdmi_videoCaps.numExtendedVideoCodes=pHdmi->numExtendedvideoCodes;
                pHdmi->hdmi_videoCaps.num3DStructures=pHdmi->num3DStructures;
                pHdmi->hdmi_videoCaps.num3DExts=pHdmi->num3DExts;
                if (pHdmi->numvideoCodes)
                {
                    pHdmi->hdmi_videoCaps.videoCodes=malloc(pHdmi->hdmi_videoCaps.numVideoCodes*sizeof(uint8_t));
                    if (pHdmi->hdmi_videoCaps.videoCodes == NULL)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"No Memory");
                    }
                }
                else
                {
                    pHdmi->hdmi_videoCaps.videoCodes = NULL;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"No video code is supported");
                }

                if (pHdmi->numExtendedvideoCodes)
                {
                    pHdmi->hdmi_videoCaps.extendedVideoCodes=malloc(pHdmi->hdmi_videoCaps.numExtendedVideoCodes*sizeof(uint8_t));
                    if (pHdmi->hdmi_videoCaps.extendedVideoCodes == NULL)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"No Memory");
                    }
                }
                else
                {
                    pHdmi->hdmi_videoCaps.extendedVideoCodes = NULL;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI devices does not support  extended video codes ");
                }

                if (pHdmi->num3DStructures)
                {
                    pHdmi->hdmi_videoCaps.a3DStructures=malloc(pHdmi->hdmi_videoCaps.num3DStructures*sizeof(uint8_t));
                    if (pHdmi->hdmi_videoCaps.a3DStructures == NULL)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"No Memory");
                    }
                }
                else
                {
                    pHdmi->hdmi_videoCaps.a3DStructures = NULL;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device does not support any 3D structure");
                }

                if (pHdmi->num3DExts)
                {
                    pHdmi->hdmi_videoCaps.a3DExts=malloc(pHdmi->hdmi_videoCaps.num3DExts*sizeof(uint8_t));
                    if (pHdmi->hdmi_videoCaps.a3DExts == NULL)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"No Memory");
                    }
                }
                else
                {
                    pHdmi->hdmi_videoCaps.a3DExts = NULL;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device does not support any 3D Extended data");
                }
                rv=HDMI_IOCTL(pHdmi->fd,HDMI_GET_VIDEO_CAPS,&pHdmi->hdmi_videoCaps);
                if(rv<0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_VIDEO_CAPS failed with rv=%d errno=%d",rv,errno);
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_VIDEO_CAPS successful");
                    for (idx=0;idx<pHdmi->numvideoCodes;idx++)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Supported Videocode[%d] = %d",idx,pHdmi->hdmi_videoCaps.videoCodes[idx]);
                    }
                }

                if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
                {
                    SHIM_GetHDMIPixelFormat_ColourDepthCaps(pHdmi);
                }

                SHIM_GetHDMIDriverColorimetry(pHdmi);
                /*else statement not needed as the version validation is already done above*/

            }
            if(numBlenderConnections>0)
            {
                pHdmi->attachments_list.blenderIds= SHIM_HDMI_MALLOC(numBlenderConnections * sizeof(uint8_t));
            }
            if(numSPDIFConnections>0)
            {
                pHdmi->attachments_list.spdifFormatterIds= SHIM_HDMI_MALLOC(numSPDIFConnections * sizeof(uint8_t));
            }

            if((pHdmi->attachments_list.blenderIds) && (pHdmi->attachments_list.spdifFormatterIds))
            {
                /* Retrieve the HDMI sources that it can be attached to */
                rv=HDMI_IOCTL(pHdmi->fd,HDMI_GET_CONNECTION_IDS,&pHdmi->attachments_list);
                if(rv<0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_IDS ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                    usRetVal = NOT_OK;
                    break;
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_CONNECTION_IDS Success");
                    for(i=0;i<numBlenderConnections;++i)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SetupInterface HDMI can be connected to blender %d ",pHdmi->attachments_list.blenderIds[i]);
                    }
                    for(i=0;i<numSPDIFConnections;++i)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SetupInterface HDMI can be connected to spdifformatter %d ",pHdmi->attachments_list.    spdifFormatterIds[i]);
                    }
                }
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," malloc failed for spdifFormatterIds or blenderIds ");
                usRetVal = NOT_OK;
                break;
            }

            /* Select the blender Id appropriately from pHdmi->attachments_list.blenderIds[] */
            /*  API to get HD Blender ID from Configuration*/
            usRetVal = SHIM_BLENDER_GetHDBlenderID(&pHdmi->attachments.blenderId);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get HD Blender Id  and status %u***", usRetVal);
                break;
            }
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HD Blender ID :%u",pHdmi->attachments.blenderId);
#ifdef SPDIF_SUPPORTED

            if (numSPDIFConnections > SHIM_CONFIG_NUM_SPDIF_DEVICES)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI capabilities for SPDIF attachments [%d] is beyond SHIM_CONFIG_NUM_SPDIF_DEVICES [%d]",numSPDIFConnections,SHIM_CONFIG_NUM_SPDIF_DEVICES);
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Check the cdi profile for the correct number of SPDIFF supported, HDMI Capabilities and cross verify shim_config.mk");
            }

            for (idx= 0;idx< numSPDIFConnections;idx++)
            {
                if (gSPDIFDevice[pHdmi->attachments_list.spdifFormatterIds[idx]].consumer == SHIM_SPDIFF_NO_ATTACHMENT)
                {
                    pHdmi->attachments.spdifFormatterId=pHdmi->attachments_list.spdifFormatterIds[idx];
                    gSPDIFDevice[pHdmi->attachments_list.spdifFormatterIds[idx]].consumer = SHIM_SPDIFF_HDMI_ATTACHMENT;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Using SPDIF formatter for HDMI, index : %d", idx);
                    break;
                }
            }
            if (idx == numSPDIFConnections)
            {
                pHdmi->attachments.spdifFormatterId=pHdmi->attachments_list.spdifFormatterIds[idx-1];
                gSPDIFDevice[pHdmi->attachments_list.spdifFormatterIds[idx-1]].consumer |= SHIM_SPDIFF_HDMI_ATTACHMENT;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reusing the SPDIF formatter for HDMI, spdif index : %d", idx-1);
            }

            SHIM_PostDigitalAudioDelaytoCore(HDMI_OUTPUT);

#else
#error "SHIM_HDMI_IfaceSetup : For HDMI support one SPDIF is needed . define SPDIF_SUPPORTED "
#endif
        }
        /* Attach HDMI device to the sources */

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"connecting hdmi to blender %d and spdif %d",pHdmi->attachments.blenderId,pHdmi->attachments.spdifFormatterId);
        rv = HDMI_IOCTL (pHdmi->fd, HDMI_ATTACH_SOURCE, &pHdmi->attachments);
        if(rv < 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_ATTACH_SOURCE  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
            usRetVal = NOT_OK;
            break;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI attached to the sources successfully");
            pHdmi->hdmi_state = HDMI_ATTACHED;

            SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
        }

    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"usRetVal=%u",usRetVal);
    return usRetVal;
}

#ifdef SHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SHIM_HDMI_GetNumberofDevices
 *  Description   : To inform the Number of HDMI devices supported
 *
 *  OUTPUTS: number of HDMI devices supported
 *
 *  Returns       : OK   - On success
 *          NOT_OK  - On Error
 *                  PARAMETER_ERROR - on Invalid paramater
 ******************************************************************************/
HDI_STATUS SHIM_HDMI_GetNumberofDevices (DEVICE_NO *pNum_devices_p)
{
    HDI_STATUS  usRetVal = OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    *pNum_devices_p = SHIM_HDMI_MAX_DEVICES;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"usRetVal=%u",usRetVal);
    return usRetVal;

}
/*******************************************************************************
 *
 *  Function Name : SHIM_HDMI_GetDeviceCapability
 *  Description   : To inform the device capabilities for the given device instance
 *
 *  INPUTS:   HDMI device number
 *  OUTPUTS:  specificied device capabilities
 *
 *  Returns       : OK   - On success
 *          NOT_OK  - On Error
 *                  PARAMETER_ERROR - on Invalid paramater
 ******************************************************************************/
HDI_STATUS SHIM_HDMI_GetDeviceCapability (DEVICE_NO device_no,
                                          HDI_DEVICE_CAPABILITY *capability_p)
{
    HDI_STATUS  usRetVal = OK;
    UBYTE os_err = 0;
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"HDMI device number:%d",device_no);
    if (device_no <0 ||device_no > SHIM_HDMI_MAX_DEVICES)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"device_no parameter error");
        return PARAMETER_ERROR;
    }

    pHdmi = &g_Hdmi[device_no];

    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,& os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
        return NOT_OK;
    }


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," hdmiVersion - 0x%X\n", pHdmi->hdmi_version);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," hdcpVersion - 0x%X\n", pHdmi->hdcp_version);

    capability_p->version =SHIM_HDMI_HARDWARE_VERSION;

    switch(pHdmi->hdmi_version)
    {
        case HDMI_SPEC_HDMI_1_0:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
        case HDMI_SPEC_HDMI_1_1:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
        case HDMI_SPEC_HDMI_1_2:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 2;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
        case HDMI_SPEC_HDMI_1_2a:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 2;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='a';
            break;
        case HDMI_SPEC_HDMI_1_3:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 3;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
        case HDMI_SPEC_HDMI_1_3a:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 3;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='a';
            break;

        case HDMI_SPEC_HDMI_1_4:

#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v2.hdmi_version_minor =4;
            capability_p->device_info.hdmi_info_v2.hdmi_version_revision =0;
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 4;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
#endif  /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/

        case HDMI_SPEC_HDMI_1_4a:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v2.hdmi_version_minor = 4;
            capability_p->device_info.hdmi_info_v2.hdmi_version_revision ='a';
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 4;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='a';
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        case HDMI_SPEC_HDMI_1_4b:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v2.hdmi_version_minor = 4;
            capability_p->device_info.hdmi_info_v2.hdmi_version_revision ='b';
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 4;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='b';
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        case HDMI_SPEC_HDMI_2_0:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdmi_version_major = 2;
            capability_p->device_info.hdmi_info_v2.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v2.hdmi_version_revision ='0';
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 2;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='0';
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        case HDMI_SPEC_HDMI_2_0a:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdmi_version_major = 2;
            capability_p->device_info.hdmi_info_v2.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v2.hdmi_version_revision ='a';
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 2;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision ='a';
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        default:
            capability_p->device_info.hdmi_info_v1.hdmi_version_major = 0;
            capability_p->device_info.hdmi_info_v1.hdmi_version_minor = 0;
            capability_p->device_info.hdmi_info_v1.hdmi_version_revision =0;
            break;
    }
    
    switch(pHdmi->hdcp_version)
    {
        case HDMI_SPEC_HDCP_1_0:
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor  = 0;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision =0;
            break;
        case HDMI_SPEC_HDCP_1_1:
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision =0;
            break;
        case HDMI_SPEC_HDCP_1_2:
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 2;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision =0;
            break;
        case HDMI_SPEC_HDCP_1_3:
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 3;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision=0;
            break;
        case HDMI_SPEC_HDCP_1_4:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v2.hdcp_version_minor = 4;
            capability_p->device_info.hdmi_info_v2.hdcp_version_revision=0;
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 1;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 4;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision=0;
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        case HDMI_SPEC_HDCP_2_2:
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
            capability_p->device_info.hdmi_info_v2.hdcp_version_major = 2;
            capability_p->device_info.hdmi_info_v2.hdcp_version_minor = 2;
            capability_p->device_info.hdmi_info_v2.hdcp_version_revision=0;
            break;
#else
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 2;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 2;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision=0;
            break;
#endif /*(SHIM_STEREOSCOPIC_3D_SUPPORT)*/
        default:
            capability_p->device_info.hdmi_info_v1.hdcp_version_major = 0;
            capability_p->device_info.hdmi_info_v1.hdcp_version_minor = 0;
            capability_p->device_info.hdmi_info_v1.hdcp_version_revision =0;
            break;
    }
/*updating the 3D capabilities to CORE*/
#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT


    capability_p->device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_3D_ext_data=
                            SHIM_ConvertCDIValuestoHDI(pHdmi->hdmi_videoCaps.a3DExts,
                                                  pHdmi->hdmi_videoCaps.num3DExts,
                                                  (hdmi_cdi_hdi_conversion_map*)a3d_ext_data_map,SHIM_MAX_NB_3D_EXT_DATA );
    capability_p->device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_3d_Structure=
                            SHIM_ConvertCDIValuestoHDI(pHdmi->hdmi_videoCaps.a3DStructures,
                                                  pHdmi->hdmi_videoCaps.num3DStructures,
                                                  (hdmi_cdi_hdi_conversion_map*)a3d_structure_map,SHIM_MAX_NB_3D_STRUCTURES );
    capability_p->device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_vic=
                            SHIM_ConvertCDIValuestoHDI(pHdmi->hdmi_videoCaps.extendedVideoCodes,
                                                  pHdmi->hdmi_videoCaps.numExtendedVideoCodes,
                                                  (hdmi_cdi_hdi_conversion_map*)avideo_code_map,SHIM_MAX_NB_EXTENDED_VIDEO_CODES );
#endif /*SHIM_STEREOSCOPIC_3D_SUPPORT*/
    OSSemPost(pHdmi->pSem);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"usRetVal=%u",usRetVal);
    return usRetVal;
}
#endif


#ifdef SHIM_STEREOSCOPIC_3D_SUPPORT
/* The function converts the CDI capabilities to HDI equivalents, given the mapping table */
UBYTE SHIM_ConvertCDIValuestoHDI(uint8_t *cdi_caps,uint32_t nb_caps_items,
                                hdmi_cdi_hdi_conversion_map *cdi_hdi_map,uint32_t nb_cdi_items)
{
    UBYTE hdi_equivalent = 0;
    uint32_t cdi_idx = nb_cdi_items;

    for (;nb_caps_items>0;nb_caps_items--)
    {
        for(cdi_idx=0;cdi_idx<nb_cdi_items;cdi_idx++)
        {
            /* Check for the matching of CDI value in the mapping table */
            if (cdi_caps[nb_caps_items] == cdi_hdi_map[cdi_idx].cdi_value)
            {
                hdi_equivalent |= cdi_hdi_map[cdi_idx].hdi_value;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"CDI %#x : HDI%#x",cdi_caps[nb_caps_items],hdi_equivalent);
                break;
            }
        }
        /* If the CDI value is not found in the mapping table */
        if (cdi_idx == nb_cdi_items)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid CDI data : %#x. No matching HDI equivalent found",cdi_caps[nb_caps_items]);
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDI Capability : %#x",hdi_equivalent);
    return hdi_equivalent;
}
#endif





/******************************************************************************
 * Function    :  SHIM_HDMI_Start
 * Description :  This API is used to Start HDMI device first and then start authentication if required
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 *      bAuthStart ->Flag to start Authentication
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_Start(SHIM_HDMI_t *pHdmi, bool bAuthStart)
{
    HDI_STATUS HDIStatus= OK;
    int iRetVal;

    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
#ifdef SHIM_HDMI_STANDBY_SUPPORTED
        if(pHdmi->hdmi_standby)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI is in stand by mode =%d ",pHdmi->hdmi_standby);
            HDIStatus = OK;
            break;
        }
#endif

        if(pHdmi->hdmi_state == HDMI_READY)
        {
            /* Start HDMI device */
            iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_START,pHdmi->protocol);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_START ioctl failed, iRetVal = %d, Error message :: %s (errno = %d) protocol :%d (1=DVI, 2=HDMI)", iRetVal,strerror(errno),errno,pHdmi->protocol);
                HDIStatus = NOT_OK;
                break;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI STARTED with  protocol :%d (1=DVI, 2=HDMI)",pHdmi->protocol);
                pHdmi->hdmi_state = HDMI_AV_RUNNING;
                pHdmi->running=TRUE;
                pHdmi->hdcp_state = HDCP_DISABLED;

                SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);

                HDIStatus = OK;
            }
        }
        else
        {
             HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI state is not ready = %d ",pHdmi->hdmi_state);
        }

        /* Initiate HDCP authentication if authentication has to be started only i.e. bAuthStart is set */
        if(bAuthStart )
        {

#ifdef SHIM_HDMI_DEVICE_DEBUG
            /* If the device is started with HDMI mode,
               then the bstatus register shall reflect the HDMI mode */
            if(pHdmi->protocol == HDMI_PROTOCOL_HDMI)
            {
                OSTimeDly(10); /* 100ms delay for the availability of HDCP registers of revicers to Transimitter */
                HDIStatus = SHIM_HDMI_ReqBStatus(pHdmi);
                if(HDIStatus != OK || !pHdmi->bstatusRetrieval) /* ||  !pHdmi->bRxBStatusHDMImode )) */
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIEnableHDCPXt:BStatus retrieval failed or   HDCP Reciever is not ready or active  ");
                }
            }

#endif

            HDIStatus = SHIM_HDMI_WriteFifo(SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST);
            if(HDIStatus != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_WriteFifo failed %d", HDIStatus);
            }
        }
    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",HDIStatus);
    return HDIStatus;
}

static HDI_STATUS SHIM_HDMI_HDCP_Start(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS HDIStatus= OK;
    int iRetVal;
    uint8_t hdcp_protocol;
    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

#ifdef SHIM_HDMI_STANDBY_SUPPORTED
        if(pHdmi->hdmi_standby)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI is in stand by mode =%d ",pHdmi->hdmi_standby);
            HDIStatus = OK;
            break;
        }
#endif

        if(pHdmi->hdmi_state == HDMI_AV_RUNNING && pHdmi->hdcp_state == HDCP_DISABLED)
        {

#ifdef SHIM_HDMI_HDCP_SUPPORT
            /* HDCP Configuration : checkPjIntegrity = 0 for HDCP 1.0 Support */
            HDMIHDCPConfiguration hdcp_configure;



             /* if driver supports HDCP2.2, need to use the set protocol and content stream type */
            if (pHdmi->hdcp_version >= HDMI_SPEC_HDCP_2_2)
            {

                hdcp_protocol = SHIM_MAP_HDCP_PROTOCOL (pHdmi->curr_hdcp_protocol);

                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Selected protocol : %d",hdcp_protocol);
                iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_SET_PROTOCOL,&hdcp_protocol);
                if(iRetVal < 0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_SET_PROTOCOL ioctl failed, iRetVal = %d, Error message :: %s (errno = %d)", iRetVal,strerror(errno),errno);
                    HDIStatus = NOT_OK;
                    break;
                }

                if (pHdmi->curr_hdcp_protocol == HDISHIM_HDCP_VER_2_2)
                {
                    iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_SET_CONTENT_STREAM_TYPE,&pHdmi->csm_type);
                    if(iRetVal < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_SET_CONTENT_STREAM_TYPE ioctl failed, iRetVal = %d, Error message :: %s (errno = %d)", iRetVal,strerror(errno),errno);
#if 0
                        HDIStatus = NOT_OK;
                        break;
#endif
                    }
                }


            }

            hdcp_configure.encryptionStartTime = 150; /* Minimum 100ms delay between authentication and encryption start */
            if(pHdmi->bcapsRetrieval)
            {
                switch(pHdmi->hdcp_enc_signal)
                {
                case HDCP_ENCRYPTION_OESS:
                    hdcp_configure.checkPjIntegrity = 0;
                    break;
#ifdef SHIM_HDMI_HDCP_ENCRYPTION_CONTROL
                case HDCP_ENCRYPTION_EESS:
                    hdcp_configure.checkPjIntegrity = 1;
                    break;
#endif
                default:
                    hdcp_configure.checkPjIntegrity = 0;
                    break;
                }
            }



            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_CONFIGURE,&hdcp_configure);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_CONFIGURE ioctl failed, iRetVal = %d, Error message :: %s (errno = %d)", iRetVal,strerror(errno),errno);
                HDIStatus = NOT_OK;
                break;
            }

            OSTimeDly(SHIM_HDMI_HDCP_AUTHENTICATION_START_DELAY);

            /* Initiate HDCP Authentication */
            iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_HDCP_START_AUTHENTICATION,NULL);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_START_AUTHENTICATION ioctl failed, iRetVal = %d, Error message :: %s (errno = %d)", iRetVal,strerror(errno),errno);
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Started HDCP AUTHENTICATION");
                pHdmi->hdcp_state = HDCP_AUTHENTICATING;
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                HDIStatus = OK;
            }
#else
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP is not supported");
#endif /* SHIM_HDMI_HDCP_SUPPORT */
        }
        else
        {
           HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI state is invalid Hdmi state :%d and Hdcp State :%d",pHdmi->hdmi_state,pHdmi->hdcp_state);
        }
    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",HDIStatus);
    return HDIStatus;
}


static HDI_STATUS SHIM_HDCP_Stop(SHIM_HDMI_t *pHdmi)
{

    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    int rv;

    rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
    if(rv == -1)
    {
       HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
    }

    if (!(pHdmi->status.powered && pHdmi->status.attached))
    {
       HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI Cable Unplugged   Powered : %d  Attached : %d",pHdmi->status.powered,pHdmi->status.attached);
       usRetVal = OK;
    }
    else
    {
        if(( pHdmi->hdcp_state == HDCP_AUTHENTICATED || pHdmi->hdcp_state == HDCP_AUTHENTICATING) && (usRetVal != NOT_OK))
        {
            rv = HDMI_IOCTL (pHdmi->fd, HDMI_HDCP_ENCRYPTION_CONTROL, FALSE);
            if (rv != 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_ENCRYPTION_CONTROL Disable failed");
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_ENCRYPTION_CONTROL Disabled");
            }
            pHdmi->hdcpEnabled = false;
            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
            rv = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_STOP_AUTHENTICATION,NULL);
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_STOP_AUTHENTICATION ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_STOP_AUTHENTICATION ioctl Success");
                usRetVal = OK;
                pHdmi->hdcp_state = HDCP_DISABLED;
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
            }
        }

    }
#endif
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_Stop
 * Description :  This API is used to Stop HDMI device and then disable/retain HDCP encryption status if required
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 *      bReatainHDCPEncrytionFlag ->Flag to disable/retain HDCP encryption status
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_Stop(SHIM_HDMI_t *pHdmi, bool bReatainHDCPEncrytionFlag)
{
    HDI_STATUS HDIStatus= OK;
    int iRetVal;
    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

#ifdef SHIM_HDMI_STANDBY_SUPPORTED
        if(pHdmi->hdmi_standby)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI is in stand by mode =%d ",pHdmi->hdmi_standby);
            HDIStatus = OK;
            break;
        }
#endif

#ifdef SHIM_HDMI_HDCP_SUPPORT
        /* Disable encryption if HDCP encryption is enabled*/
        /* Stop authentication if HDCP authentication is initiated*/
        if(pHdmi->hdcp_state == HDCP_AUTHENTICATED || pHdmi->hdcp_state == HDCP_AUTHENTICATING)
        {
            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_ENCRYPTION_CONTROL,FALSE);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_ENCRYPTION_CONTROL ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                HDIStatus = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabled HDMI_HDCP_ENCRYPTION_CONTROL");
                HDIStatus = OK;
            }

            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_STOP_AUTHENTICATION,NULL);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_STOP_AUTHENTICATION ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                HDIStatus = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Stopped HDCP AUTHENTICATION Successfully");
                pHdmi->hdcp_state = HDCP_DISABLED;
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                HDIStatus = OK;
            }
        }
        /* Disable HDCP encryption flag if bReatainHDCPEncrytionFlag is not set */
        if(!bReatainHDCPEncrytionFlag)
        {
            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED ;
        }

#endif /* SHIM_HDMI_HDCP_SUPPORT */
        /* Stop HDMI device if it is running */

        if(pHdmi->hdmi_state != HDMI_READY)
        {
            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_STOP,NULL);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_STOP ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                HDIStatus = NOT_OK;
            }
            else
            {
                pHdmi->hdmi_state = HDMI_READY;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_STOP ioctl SUCCESS");
                pHdmi->hdcp_state = HDCP_NONE;
                HDIStatus = OK;

                SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI HDCP state is already stopped and in ready state");
        }
    }while(0);

   HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",HDIStatus);

   return HDIStatus;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_HandleOpMode
 * Description :  This API process the operation mode and set the HDMI interface appropriately
 * Inputs      :  mode -> Specifies the operation mode standby(1) or normal(0)
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_HandleOpMode(OPERATING_MODES mode)
{
    HDI_STATUS usRetVal = OK;
#ifdef SHIM_HDMI_STANDBY_SUPPORTED
    bool bReatainHDCPEncrytionFlag;
    bool bAuthStart;
    UBYTE os_err = 0;
    int iRetVal;
    uint8_t uiDevCnt;
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Operation Mode = %d (NORMAL=0 and STANDBY=1)",mode);

        for(uiDevCnt=0;uiDevCnt < SHIM_HDMI_MAX_DEVICES;uiDevCnt++)
        {
            pHdmi = &g_Hdmi[uiDevCnt];
            OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,& os_err);
            if(os_err!=OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
                usRetVal=NOT_OK;
                break;
            }
            switch(mode)
            {
            case NORMAL_MODE:
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(NORMAL MODE) pHdmi->hdmi_state = %d",pHdmi->hdmi_state);

#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
                if(pHdmi->hdmi_state == HDMI_CLOSED)
                {
                    int hdcp_event_subscribe =  HDMI_EVENT_HOTPLUGGED | HDMI_EVENT_HOTUNPLUG;
                    int rv=-1;
                    iRetVal =SHIM_HDMI_Setup();
                    if(iRetVal != OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device setup failed status %u***",iRetVal);
                        break;
                    }

#ifdef SHIM_HDMI_CEC_SUPPORT
                    hdcp_event_subscribe |= HDMI_EVENT_CEC_RECEIVED;
#endif /* SHIM_HDMI_CEC_SUPPORT */
#if defined(SHIM_HDMI_HDCP_SUPPORT)
                    hdcp_event_subscribe |= (HDMI_EVENT_CP_AUTHENTICATED | HDMI_EVENT_CP_AUTHENTICATION_FAILED
                          | HDMI_EVENT_CP_KSV_REVOKED   | HDMI_EVENT_CP_KSV_INVALID
                          | HDMI_EVENT_CP_LINK_INTEGRITY_FAILED
                          | HDMI_EVENT_CP_LINK_INTEGRITY_NO_ACK);
                    if (pHdmi->hdcp_version == HDISHIM_HDCP_VER_2_2 )//if (pHdmi->hdcp_version == HDMI_SPEC_HDCP_2_2 )
                    {
                        hdcp_event_subscribe |= (HDMI_EVENT_CP_REPEATER
                          | HDMI_EVENT_CP_REAUTH_REQ
                          | HDMI_EVENT_CP_MAX_DEVS_EXCEEDED
                          | HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED
                          | HDMI_EVENT_CP_HDCP2_LEGACY_DEVICE_DOWNSTREAM
                          | HDMI_EVENT_CP_HDCP1_DEVICE_DOWNSTREAM);
                    }
#endif /* SHIM_HDMI_HDCP_SUPPORT */

                    rv = HDMI_IOCTL(pHdmi->fd, HDMI_SUBSCRIBE_EVENTS, hdcp_event_subscribe);
                    if(rv < 0) /* HDMI_SUBSCRIBE_EVENTS Failed */
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SUBSCRIBE_EVENTS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                    }

                    pHdmi->presence = true;
                    pHdmi->bRxHDCPSupport = false;
                    pHdmi->LinkIntegrityCount = 0;

                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                    pHdmi->hdcp_failed = FALSE;
                    pHdmi->hdcp2version_reg = 0;
                    pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;
                    pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;
                    pHdmi->hdcp_state = HDCP_NONE;
                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                    pHdmi->hdcpEnabled = false;
                    SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                    SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                    SHIM_HDMI_SetStandbyModeStatus(pHdmi,FALSE);

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"calling from SHIM_HDMI_HandleOpMode %d ",TRUE);
                    iRetVal = SHIM_HDMI_Configure(pHdmi, TRUE);

                    if ( usRetVal != OK )
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Configure Failed and returned %u",usRetVal);
                    }
                    iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_GET_CONNECTION_STATUS,&pHdmi->status);
                    if(iRetVal < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI powered = %d, attached = %d",pHdmi->status.powered,pHdmi->status.attached);
                    }

                    if( !(pHdmi->status.powered && pHdmi->status.attached))
                    {
                        if(TRUE == pHdmi->isHDMIStopped)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI powered = %d, attached = %d\n",pHdmi->status.powered,pHdmi->status.attached);
                            pHdmi->presence = FALSE;
                        }
                        pHdmi->isHDMIStopped = FALSE;
                    }
                }
                else
#endif /* SHIM_STANDBY_HDMI_CLOSE_SUPPORT */
                {
                    iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_GET_CONNECTION_STATUS,&pHdmi->status);
                    if(iRetVal < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI powered = %d, attached = %d",pHdmi->status.powered,pHdmi->status.attached);
                    }

                    SHIM_HDMI_SetStandbyModeStatus(pHdmi,FALSE);

                    if(pHdmi->status.powered && pHdmi->status.attached && (pHdmi->isHDMIStopped == TRUE))
                    {
                        /* Set the resolution */
                        usRetVal = SHIM_HDMI_SetResolution(pHdmi);
                        if(usRetVal != OK)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SetResolution failed");
                        }

                        pHdmi->running = TRUE;
                        pHdmi->isHDMIStopped = FALSE;
                        /* Initiate HDCP authentication if HDCP encryption enabled before it went into Standby mode */



                        if(pHdmi->hdcp_requested)
                        {
                            /* These flags have to be reset only if authentication is enabled */
                            pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;

                            /* Enable the HDCP Authorization only if Core requested */
                            bAuthStart=TRUE;
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Enabling HDCP Authentication, as requested by CORE");
                        }
                        else
                        {
                            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                            bAuthStart = FALSE;
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabling HDCP Authentication, as requested by CORE");
                        }

                        OSTimeDly(2); /* Revisit and remove if is not needed */
                        usRetVal = SHIM_HDMI_Start(pHdmi,bAuthStart);
                        if(usRetVal != OK)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Start failed");
                        }
                    }
                    else
                    {
                        if(TRUE == pHdmi->isHDMIStopped)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI powered = %d, attached = %d\n",pHdmi->status.powered,pHdmi->status.attached);
                            pHdmi->presence = FALSE;
                        }
                        pHdmi->isHDMIStopped = FALSE;
                    }
                }
#ifdef SHIM_CONFIG_HDMI_OUTLET_SUPPORT
                /* Open HDMI Outlet device */
                usRetVal = SHIM_DIGITAL_OUTLET_Open(HDMI_OUTLET, &pHdmi->f_hdmiFd);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_open for HDMI_OUTLET returned %u", usRetVal);
                }
#endif /* SHIM_CONFIG_HDMI_OUTLET_SUPPORT */
                break;

            case STANDBY_MODE:
                iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_GET_CONNECTION_STATUS,&pHdmi->status);
                if(iRetVal < 0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI powered = %d, attached = %d",pHdmi->status.powered,pHdmi->status.attached);
                }

                if((pHdmi->status.powered && pHdmi->status.attached) && (pHdmi->running == TRUE))
                {
#if defined(SHIM_HDMI_HDCP_SUPPORT) && defined(SHIM_HDMI_STANDBY_HDCP_CONTROL)
                    /*
                    * When STB comes out of Standby mode, HDCP authentication will be initiated
                    * Need to retain HDCP encryption Flag
                    */
                    bReatainHDCPEncrytionFlag = TRUE;
#else
                    /*
                    * When STB comes out of Standby mode HDCP state won't be retained.i.e. It is disabled initially.
                    * If needed, Middleware has to enable explicitly.
                    * This is Implemented for DBS
                    */
                    /* Need not retain HDCP encryption Flag */
                    bReatainHDCPEncrytionFlag = FALSE;
#endif /* SHIM_HDMI_HDCP_SUPPORT */
#ifdef SHIM_HDMI_CEC_SUPPORT
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
                    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                             "skip_cec_cmd_on_bootup:%d",skip_cec_cmd_on_bootup);
                    if (!skip_cec_cmd_on_bootup)
                    {
                        SHIM_hdmiCEC_standby(TRUE);
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                 "Skipping standby CEC command during bootup");
                    }
                    skip_cec_cmd_on_bootup = FALSE;
#else
                    SHIM_hdmiCEC_standby(TRUE);
#endif
#endif
                    usRetVal =SHIM_HDMI_Stop(pHdmi,bReatainHDCPEncrytionFlag);
                    if(usRetVal != OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed");
                    }
                    pHdmi->running = FALSE;

                    pHdmi->isHDMIStopped = TRUE;
                }
                else 
                {
#ifdef SHIM_HDMI_CEC_SUPPORT
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
/* HDMI is not running; send standby CEC if not suppressed during bootup. */
                    HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                             "skip_cec_cmd_on_bootup:%d",skip_cec_cmd_on_bootup);
                    if (!skip_cec_cmd_on_bootup)
                    {
                        SHIM_hdmiCEC_standby(TRUE);
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                 "Skipping standby CEC command during bootup");
                    }
                    skip_cec_cmd_on_bootup = FALSE;
#else
                    SHIM_hdmiCEC_standby(TRUE);
#endif
#endif
                }                
                SHIM_HDMI_SetStandbyModeStatus(pHdmi,TRUE);

#ifdef SHIM_CONFIG_HDMI_OUTLET_SUPPORT
                /* Close HDMI Outlet device */
                usRetVal = SHIM_DIGITAL_OUTLET_Close( &pHdmi->f_hdmiFd);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_Close returned %u", usRetVal);
                }
#endif /* SHIM_CONFIG_HDMI_OUTLET_SUPPORT */

#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
                usRetVal = SHIMCloseHDMIDevice();

                if(usRetVal == NOT_OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close HDMI Device ");
                }
#endif /* NEVER */
                break;
            default:
                usRetVal = PARAMETER_ERROR;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Operation Mode %u", usRetVal);
                break;
            }
            OSSemPost(pHdmi->pSem);
        }
    } while(0);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    usRetVal = OK;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Standby feature not supported and Operation Mode %u", mode);
#endif
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}


/******************************************************************************
 * Function    :  SHIM_HDMI_GetEEDIDBlock
 * Description :  This API retrieves the speicified EEDID block information
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 *      uiBlockNo ->Block Number to be retrieved
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_GetEEDIDBlock(SHIM_HDMI_t *pHdmi, uint32_t uiBlockNo)
{
    HDMIGetEEDIDBlock eedidBlock;
    HDI_STATUS usRetVal = OK;
    int iRetVal;
    int32_t edid_retry=0;


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Extract the specified EEDID block information */
    eedidBlock.blockNumber = uiBlockNo;
    eedidBlock.timeOut = 30;

    for(edid_retry=0;edid_retry<SHIM_MAX_EDID_RETRIES;edid_retry++)
    {
        if (pHdmi->caps.version >= HDMI_CAP_V2)
        {
            iRetVal = HDMI_IOCTL (pHdmi->fd, HDMI_GET_EEDID_BLOCK_EX, &eedidBlock);
        }
        else
        {
            iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_GET_EEDID_BLOCK, &eedidBlock);
        }
        if(iRetVal < 0)
        {
            pHdmi->edidRetrieval = false;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_EEDID_BLOCK ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
            usRetVal = NOT_OK;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_EEDID_BLOCK Block 0 VESA Block");
            pHdmi->edidRetrieval = true;
            /** Printing the EEDID Information **/
#ifdef SHIM_HDMI_EEDID_PRINT
            {
                int i,j;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UBYTE Block[] = {");
                for (i = 0; i < HDMI_EEDID_BLOCK_SIZE; i += 8)
                {
                    for (j = i; j < i+8; j ++)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"0x%02X, ", eedidBlock.eedid[j]);
                    }
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"\n                 ");
                }
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"};\n");
            }
#endif
            pHdmi->gEEDID[uiBlockNo] = eedidBlock;
            usRetVal = OK;
            break;
       }
    }

    if(SHIM_MAX_EDID_RETRIES == edid_retry)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"VESA EDID block retrieval fails");
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}


/******************************************************************************
 * Function    :  SHIM_HDMIParseEedidExtensionBlk
 * Description :  This API extract the extended EEDID block information
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 *      uiBlockNo ->Block Number to be retrieved
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_HDMIParseEedidExtensionBlk(SHIM_HDMI_t *pHdmi, uint32_t uiBlockNo)
{
   HDMIGetEEDIDBlock eedidBlock;
   HDI_STATUS usRetVal=OK;

    /* CEA Revision 2/3 EEDID Block */
    int i,j;
    uint8_t total_dtds = 0;
    uint8_t cea_db_tag = 0x00;
    uint8_t cea_db_length = 0x00;
    uint8_t cea_xt_tag = 0x00;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");


    eedidBlock = pHdmi->gEEDID[uiBlockNo];
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Block Number %d",uiBlockNo);


    if((eedidBlock.eedid[0] == 0x02) &&  (eedidBlock.eedid[1] >= 0x02)) /* CEA Version 2 or 3 is supported */
    {

#ifdef SHIM_HDMI_EEDID_PRINT
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UBYTE Block[] = {");
#endif
        for (i = 0; i < HDMI_EEDID_BLOCK_SIZE; i +=8)
        {
            for (j = i; j < i+8; j ++)
            {
#ifdef SHIM_HDMI_EEDID_PRINT
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"0x%02X, ", eedidBlock.eedid[j]);
#endif
                if((i == 0) && (j == 3)&& (uiBlockNo == 1))
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"\nEDID Block 1 Byte 3 = 0x%X\n", eedidBlock.eedid[j]);
                    if(eedidBlock.eedid[j] & 0x40)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Sink Supports Basic Audio\n");
                        pHdmi->edid_audioSupport = 1;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"No Audio Support in attached Sink\n");
                        pHdmi->edid_audioSupport = 0;
                    }

                    if(eedidBlock.eedid[j] & 0x10)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YCbCr 4:2:2 Support");
                        pHdmi->eedid_vic[0].bit8PixFmts |= HDMI_PIXEL_FORMAT_YCbCr422;
                        pHdmi->pixelFormat = HDMI_PIXEL_FORMAT_YCbCr422;
                    }

                    if(eedidBlock.eedid[j] & 0x20)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YCbCr 4:4:4 Support");
                        pHdmi->eedid_vic[0].bit8PixFmts|= HDMI_PIXEL_FORMAT_YCbCr444;
                        pHdmi->pixelFormat = HDMI_PIXEL_FORMAT_YCbCr444;
                    }
                    pHdmi->eedid_vic[0].bit8PixFmts|= SHIM_HDMI_PIXEL_FORMAT_RGB; /* Its not 0x00 but 0x10 */

                    total_dtds = LOWER_NIBBLE(eedidBlock.eedid[j]);
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Total Number of DTDs = %d, bit8-Pixelformats : %#x",total_dtds,pHdmi->eedid_vic[0].bit8PixFmts);
                }
            }
#ifdef SHIM_HDMI_EEDID_PRINT
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"\n                 ");
#endif
        }
#ifdef SHIM_HDMI_EEDID_PRINT
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"};\n");
#endif

        /* VSDB Parsing */
        for(i = SHIM_HDMI_EEDID_EXT_DATA_BLOCK_COLLECTION; i < HDMI_EEDID_BLOCK_SIZE; i++)
        {
            cea_db_tag = eedidBlock.eedid[i] >> 5;
            cea_db_length = eedidBlock.eedid[i] & 0x1F;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"Position : %u, Tag : %u  Length : %u",i,cea_db_tag,cea_db_length);
            switch(cea_db_tag)
            {
                case EDID_CeaDBTag_VSDB:
                {
                    uint8_t deep_colour,ycbcr_deep_colour;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_VSDB, length : %u, Position : %u",cea_db_length,i);
                    if (eedidBlock.eedid[i+1] == 0x03 && eedidBlock.eedid[i+2] == 0x0C && eedidBlock.eedid[i+3] == 0x00)
                    {

                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Rx VSDB --> Sink is HDMI Compatible");
                        pHdmi->edid_interface = HDMI_DIGITAL_INTERFACE;

#ifdef SHIM_HDMI_CEC_SUPPORT
                        pHdmi->cec_src_physical_addr[0] = eedidBlock.eedid[i+4];
                        pHdmi->cec_src_physical_addr[1] = eedidBlock.eedid[i+5];
                        if( (pHdmi->cec_src_physical_addr[0]!=0) || (pHdmi->cec_src_physical_addr[1]!=0) )
                        {
                            g_hdmicec.cecEnable = TRUE;
                            g_hdmicec.oneTouchPlay =  TRUE;
                            g_hdmicec.standBy = TRUE;
                        }
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," CEC== cec_src_physical_addr => pHdmi->cec_src_physical_addr[0] = %d, pHdmi->cec_src_physical_addr[1] = %d ",pHdmi->cec_src_physical_addr[0], pHdmi->cec_src_physical_addr[1] );
#endif /* SHIM_HDMI_CEC_SUPPORT */
                        deep_colour = eedidBlock.eedid[i+6];
                        ycbcr_deep_colour = (deep_colour & 0x08) ? (HDMI_PIXEL_FORMAT_YCbCr444 | HDMI_PIXEL_FORMAT_YCbCr422) : 0;
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"RGB/444/422 deep_colour Support:%#x  0x40=>16bit, 0x20=>12bit, 0x10=>10bit",deep_colour);
                        if (deep_colour & 0x40)
                        {
                        pHdmi->eedid_vic[0].bit16PixFmts |= (SHIM_HDMI_PIXEL_FORMAT_RGB | ycbcr_deep_colour);
                        }
                        if (deep_colour & 0x20)
                        {
                            pHdmi->eedid_vic[0].bit12PixFmts |= (SHIM_HDMI_PIXEL_FORMAT_RGB | ycbcr_deep_colour);
                        }
                        if (deep_colour & 0x10)
                        {
                            pHdmi->eedid_vic[0].bit10PixFmts |= (SHIM_HDMI_PIXEL_FORMAT_RGB | ycbcr_deep_colour);
                        }

                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Pixelformats 8bit-pix : %#x   10bit-pix : %#x   12bit-pix : %#x   16bit-pix : %#x",
                                pHdmi->eedid_vic[0].bit8PixFmts,pHdmi->eedid_vic[0].bit10PixFmts,pHdmi->eedid_vic[0].bit12PixFmts,pHdmi->eedid_vic[0].bit16PixFmts);
                        i += cea_db_length;


                        /* HF-VSDB handling */

                        cea_db_tag = eedidBlock.eedid[i+1] >> 5;
                        cea_db_length = eedidBlock.eedid[i+1] & 0x1F;
                        if ((cea_db_tag== 0x03) && (eedidBlock.eedid[i+2] ==0xD8) &&(eedidBlock.eedid[i+3] == 0x5D) && (eedidBlock.eedid[i+4] == 0xC4 ))
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HF VSDB tag found , length : %u position : %u ",cea_db_length,i+1);
                            if(eedidBlock.eedid[i+7] & 0x80)
                            {
                                pHdmi->bSCDC_present = true;
                            }

                            if (cea_db_length >= 7)
                            {
                                if (eedidBlock.eedid[i+8] & 0x1)
                                {
                                    pHdmi->eedid_vic[0].bit10PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
                                }
                                if (eedidBlock.eedid[i+8] & 0x2)
                                {
                                    pHdmi->eedid_vic[0].bit12PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
                                }
                                if (eedidBlock.eedid[i+8] & 0x4)
                                {
                                    pHdmi->eedid_vic[0].bit16PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
                                }
                            }
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HF VSDB tag - YCrCb420 Deep Colour support : %#x  0x1=>bit10, 0x2=> bit12, 0x4=>bit16 " ,eedidBlock.eedid[i+8]);
                            i += cea_db_length+1;
                        }
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_VSDB non supported %#x %#x %#x",eedidBlock.eedid[i+1],eedidBlock.eedid[i+2],eedidBlock.eedid[i+3]);
                         i += cea_db_length;
                    }

                }
                break;
                case EDID_CeaDBTag_RESERVED0:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_RESERVED0, length : %u  Position : %u",cea_db_length,i);
                    i += cea_db_length;
                    break;
                case EDID_CeaDBTag_RESERVED5:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_RESERVED5, length : %u  Position : %u",cea_db_length,i);
                    i += cea_db_length;
                    break;
                case EDID_CeaDBTag_RESERVED6:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_RESERVED6, length : %u   Position : %u",cea_db_length,i);
                    i += cea_db_length;
                    break;
                case EDID_CeaDBTag_ExtendedDB:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_ExtendedDB, length : %u   Position : %u",cea_db_length,i);
                    cea_xt_tag = eedidBlock.eedid[i+1];
                    switch (cea_xt_tag)
                    {
                        case EDID_CeaDBExtTag_VideoCapabilityDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VideoCapabilityDB");
                            break;
                        case EDID_CeaDBExtTag_VendorSpecificVideoDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VendorSpecificVideoDB");
                            break;
                        case EDID_CeaDBExtTag_VESADispDeviceDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VESADispDeviceDB");
                            break;
                        case EDID_CeaDBExtTag_VESAVIdeoTimingBlockExt:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VESAVIdeoTimingBlockExt");
                            break;
                        case EDID_CeaDBExtTag_ReservedHDMIVideoDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_ReservedHDMIVideoDB");
                            break;
                        case EDID_CeaDBExtTag_Reserved0:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_Reserved0");
                            break;
                        case EDID_CeaDBExtTag_VideoFormatPreferenceDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VideoFormatPreferenceDB");
                            break;
                        case EDID_CeaDBExtTag_Reserved1:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_Reserved1");
                            break;
                        case EDID_CeaDBExtTag_VendorSpecificAudioDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_VendorSpecificAudioDB");
                            break;
                        case EDID_CeaDBExtTag_Reserved2:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_Reserved2");
                            break;
                        case EDID_CeaDBExtTag_Reserved3:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_Reserved3");
                            break;
                        case EDID_CeaDBExtTag_InfoframeDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_InfoframeDB");
                            break;
                        case EDID_CeaDBExtTag_Reserved4:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_Reserved4");
                            break;
                        case EDID_CeaDBExtTag_ColorimetryDB:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_ColorimetryDB");
                             pHdmi->eedid_colorimetry = eedidBlock.eedid[i+2];
                             HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Colorimetry Supported : %#x",pHdmi->eedid_colorimetry);
                             break;
                        case EDID_CeaDBExtTag_HDRStaticMetadataDB:
                             HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_HDRStaticMetadataDB");
                             pHdmi->eedid_hdr.EOTF = eedidBlock.eedid[i+2];
                             HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EOTF : %#x",pHdmi->eedid_hdr.EOTF);
                             pHdmi->eedid_hdr.staticMetadataDescriptor = eedidBlock.eedid[i+3];
                             HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"staticMetadataDescriptor : %#x",pHdmi->eedid_hdr.staticMetadataDescriptor);
                             switch(cea_db_length - 3)
                             {
                                 case 3:
                                     pHdmi->eedid_hdr.desiredContentMinLuminanceData = eedidBlock.eedid[i+6];
                                     HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"desiredContentMinLuminanceData : %#x",pHdmi->eedid_hdr.desiredContentMinLuminanceData);
                                 case 2:
                                     pHdmi->eedid_hdr.desiredContentMaxFrameAverageLuminanceData = eedidBlock.eedid[i+5];
                                     HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"desiredContentMaxFrameAverageLuminanceData : %#x",pHdmi->eedid_hdr.desiredContentMaxFrameAverageLuminanceData);
                                 case 1:
                                     pHdmi->eedid_hdr.desiredContentMaxLuminanceData = eedidBlock.eedid[i+4];
                                     HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"desiredContentMaxLuminanceData : %#x",pHdmi->eedid_hdr.desiredContentMaxLuminanceData);
                                 break;
                                 default :
                                 break;
                             }
                             break;
                        case EDID_CeaDBExtTag_YCbCr420VideoDB:
                            {
                                uint8_t k=0;
                                uint8_t svd = 0;

                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBExtTag_YCbCr420VideoDB");

                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YCbCr420 Supported video codes are below");
                                for (k=0;k<cea_db_length-1;k++)
                                {
                                    svd = eedidBlock.eedid[i+2+k];
                                    pHdmi->eedid_vic[svd].bit8PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YcbCr420[%d] = %u",k,svd);
                                }
                            }
                            pHdmi->eedid_vic[0].bit8PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
                            break;
                        case EDID_CeaDBExtTag_YCbCr420CapabilityMapDataBlock:
                            {
                                uint8_t k=0;
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YCbCr420 Capability Map DB are below");
                                for (k=0;k<cea_db_length-1;k++)
                                {
                                    pHdmi->ycbcr420_cmdb[k] = eedidBlock.eedid[i+2+k];
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"YcbCr420CMDB[%d] = %#x",k,pHdmi->ycbcr420_cmdb[k]);
                                }
                                pHdmi->ycbcr420_cmdb_len =  cea_db_length-1;
                                pHdmi->eedid_vic[0].bit8PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
                                break;
                            }
                    }

                    i += cea_db_length;
                    break;
                case EDID_CeaDBTag_AudioDB:
                {
                    uint8_t k;
                    uint8_t audio_fmt_code;

                    for( k = i+1; k <= (i + cea_db_length); k += 3)
                    {
                        audio_fmt_code = eedidBlock.eedid[k];
                        audio_fmt_code &= 0x7F;
                        audio_fmt_code >>= 3;
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Format Code = %d",audio_fmt_code);
                        switch(audio_fmt_code)
                        {
                        case AudioFmt_AC3:
                        case AudioFmt_DDPlus:
                            pHdmi->HDTV_AC3Support = TRUE;
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Digital Dolby or AC3 is supported");
                            break;
                        default:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Digital Dolby or AC3 s not supported");
                            break;
                        }
                    }
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio DataBlock [start]\nUBYTE[] = ");
                    for(k = i+1; k <= (i + cea_db_length); k++)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%02X,",eedidBlock.eedid[k]);
                    }
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio DataBlock [end]");
                    i += cea_db_length;
                    break;
                }

                case EDID_CeaDBTag_VideoDB:
                {
                    uint8_t k,idx = pHdmi->eedid_vdb.nb_vic;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"EDID_CeaDBTag_VideoDB , length = %u Position : %u",cea_db_length,i);
                    for( k = i+1; k <= (i + cea_db_length); k += 1, idx++)
                    {
                        if ((eedidBlock.eedid[k] & 0x7F) > 0)
                        {
                            pHdmi->eedid_vic[eedidBlock.eedid[k]& 0x7F].bit8PixFmts = SHIM_HDMI_PIXEL_FORMAT_RGB; /* ignoring the native bit, since we have video codes < 127 now */
                        }
                        pHdmi->eedid_vdb.vic[idx] = eedidBlock.eedid[k]& 0x7F;

                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EDID_CeaDBTag_VideoDB, VIC[%u] = %u",idx,pHdmi->eedid_vdb.vic[idx]);
                    }
                    pHdmi->eedid_vdb.nb_vic = idx;
                    i += cea_db_length;
                    break;
                }

                case EDID_CeaDBTag_SpeakerDB:
                    i += cea_db_length;
                    break;
                default:
                    break;
            }

        }
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CEA Revision is not compatible (<2) %d",eedidBlock.eedid[1]);
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}

static void SHIM_ConsolidateEEDIDVideoCodeSupport(SHIM_HDMI_t *pHdmi)
{
    uint16_t vic_idx = 0;
    uint16_t cmdb_idx = 0;
    uint16_t max_cmdb_size = pHdmi->ycbcr420_cmdb_len;
    uint16_t cmdb_data;
    uint16_t frameRate = 0;
    HDI_STATUS usRetVal = OK;
    BOOLEAN isFourKFormat = FALSE;
    uint8_t val1 = 0;

    for (cmdb_idx =0;cmdb_idx<max_cmdb_size;cmdb_idx++)
    {
        vic_idx = 8*cmdb_idx;
        cmdb_data = pHdmi->ycbcr420_cmdb[cmdb_idx];
        while (cmdb_data)
        {

            if (cmdb_data &1)
            {
                pHdmi->eedid_vic[pHdmi->eedid_vdb.vic[vic_idx]].bit8PixFmts |= HDMI_PIXEL_FORMAT_YCbCr420;
            }
            vic_idx++;
            cmdb_data >>=1;

        }

    }

    for (vic_idx=1;vic_idx<HD_VID_CODE_MAX;vic_idx++)
    {
        if (pHdmi->eedid_vic[vic_idx].bit8PixFmts & SHIM_HDMI_PIXEL_FORMAT_RGB)
        {
            pHdmi->eedid_vic[vic_idx].bit8PixFmts |= (pHdmi->eedid_vic[0].bit8PixFmts & (HDMI_PIXEL_FORMAT_YCbCr422 | HDMI_PIXEL_FORMAT_YCbCr444));
        }
        pHdmi->eedid_vic[vic_idx].bit10PixFmts |= pHdmi->eedid_vic[0].bit10PixFmts;
        pHdmi->eedid_vic[vic_idx].bit12PixFmts |= pHdmi->eedid_vic[0].bit12PixFmts;
        pHdmi->eedid_vic[vic_idx].bit16PixFmts |= pHdmi->eedid_vic[0].bit16PixFmts;
        if(pHdmi->bSCDC_present == FALSE)
        {
            usRetVal = Get4KHdmiFormatInfo(vic_idx,&isFourKFormat,&frameRate);
            if((usRetVal == OK) &&(isFourKFormat == TRUE))
            {
                if((frameRate == 24) || (frameRate == 25) || (frameRate == 30))
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"frameRate is either 24 or 25 or 30");
                }
                else
                {
                    /*The Pixel format YCbCr420 is only  allowed for frame rate 4K@50 or 4K@60*/
                    val1 = SHIM_HDMI_PIXEL_FORMAT_RGB|HDMI_PIXEL_FORMAT_YCbCr422|HDMI_PIXEL_FORMAT_YCbCr444;
                    val1 = ~(val1);
                    pHdmi->eedid_vic[vic_idx].bit8PixFmts = pHdmi->eedid_vic[vic_idx].bit8PixFmts & val1;
                }
                /* if SCDC not present, then only 8 bit color is allowed. Setting other bit pixel formats to null */
                pHdmi->eedid_vic[vic_idx].bit10PixFmts=0;
                pHdmi->eedid_vic[vic_idx].bit12PixFmts=0;
                pHdmi->eedid_vic[vic_idx].bit16PixFmts=0;
            }
        }

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Video Code: %d  8bit-Pix : %#x   10bit-Pix:%#x  12bit-Pix: %#X  16bit-Pix : %#x",
            vic_idx,pHdmi->eedid_vic[vic_idx].bit8PixFmts,pHdmi->eedid_vic[vic_idx].bit10PixFmts,pHdmi->eedid_vic[vic_idx].bit12PixFmts,
            pHdmi->eedid_vic[vic_idx].bit16PixFmts);
    }
}

static HDI_STATUS Get4KHdmiFormatInfo(HD_VIDEO_CODE code,BOOLEAN *isFourKFormat, uint16_t *frameRate)
{
    HDI_STATUS usRetVal = NOT_OK;
    uint32_t VideoCodes4K_len = sizeof(VideoCodes4K) / sizeof(VideoCodes4K[0]);
    uint32_t vic_idx = 0;

    for(vic_idx=0; vic_idx<VideoCodes4K_len; vic_idx++)
    {
        if(VideoCodes4K[vic_idx].code == code)
        {
            *isFourKFormat = TRUE;
            *frameRate = VideoCodes4K[vic_idx].frameRate;
            usRetVal = OK;
            break;
        }
    }
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_ReadSinkEEDID
 * Description :  This API retieves the HDMI sink EEDID and cache the information
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_ReadSinkEEDID(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal = OK;
    uint32_t extensions=0,edid_index;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        /* Re-initialize the EEDID specic information */
        pHdmi->bSCDC_present = false;
        pHdmi->edid_audioSupport = false;
        pHdmi->edid_interface = DVI_DIGITAL_INTERFACE;
        pHdmi->pixelFormat = HDMI_PIXEL_FORMAT_RGB;
        pHdmi->HDTV_AC3Support =false;
        pHdmi->ycbcr420_cmdb_len = 0;
        memset (pHdmi->eedid_vic,0,sizeof(pHdmi->eedid_vic));
        memset (pHdmi->ycbcr420_cmdb,0,sizeof(pHdmi->ycbcr420_cmdb));
        memset(&pHdmi->eedid_vdb,0,sizeof(pHdmi->eedid_vdb));
        memset(&pHdmi->eedid_hdr,0,sizeof(pHdmi->eedid_hdr));
        pHdmi->eedid_colorimetry = 0x0;
        pHdmi->eedid_vdb.nb_vic = 0;

        if(pHdmi->presence != true)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device not present");
            usRetVal = NOT_OK;
            break;
        }
        if(SHIM_HDMI_GetEEDIDBlock(pHdmi,SHIM_HDMI_EEDID_VESA_BLOCK) != OK)
        {
            usRetVal = NOT_OK;
            break;
        }
#ifdef SHIM_HDMI_DEVICE_DEBUG
        /* parse EEDID VESA block and Cache the Information */
        usRetVal = SHIM_HDMIParseEedidVesaBlock(pHdmi);

        if(usRetVal !=OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parsing Eedid VESA Block failed");
        }
#endif

        extensions = pHdmi->gEEDID[SHIM_HDMI_EEDID_VESA_BLOCK].eedid[SHIM_HDMI_EEDID_EXTENSION];
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of EEDID Extensions = %d",extensions);

        if(extensions > SHIM_HDMI_EEDID_MAX_CACHE_BLOCKS)
        {
            extensions = SHIM_HDMI_EEDID_MAX_CACHE_BLOCKS;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Maximum EEDID Extensions  Reached = %d",extensions);
        }

        for(edid_index = 1; edid_index <= extensions; edid_index++)
        {
            if(SHIM_HDMI_GetEEDIDBlock(pHdmi,edid_index) != OK)
            {
                usRetVal = NOT_OK;
                break;
            }
            else
            {
                if(SHIM_HDMIParseEedidExtensionBlk(pHdmi, edid_index) !=OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parsing EedidExtension Block failed");
                }
            }

        }

        SHIM_ConsolidateEEDIDVideoCodeSupport(pHdmi);

    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",usRetVal);
    return usRetVal;
}


/*
While HPD is asserted the HDCP receiver must maintain a valid value for hdcp2version_reg available for reading by the transmitter

Bits: 7-3 : Reserved (Must be ZERO)
Bit 2 : When set to One, this HDCP receiver supports HDCP2.2
Bit 1-0 : Reserved (Must be ZERO)

*/

static HDI_STATUS SHIM_HDMI_ReqHDCP2Version(SHIM_HDMI_t * pHdmi)
{
    int iRetVal;
    HDMIHDCP2Version hdcp2version_reg= {0};

    hdcp2version_reg.timeOut = 100;

    iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_HDCP_GET_HDCP2VERSION, &hdcp2version_reg);
    if(iRetVal < 0 )
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in HDMI_HDCP_GET_hdcp2version_reg and Error message :: %s (errno =%d)",strerror(errno),errno);
        pHdmi->hdcp2version_reg = 0;
    }
    else
    {
        pHdmi->hdcp2version_reg = hdcp2version_reg.version;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"hdcp2version_reg is read, Value : %#x", hdcp2version_reg.version);

        if (pHdmi->hdcp2version_reg & HDCP2_2_BITMASK_IN_HDCP2VERSION)
        {
            pHdmi->hdcp_version_tv = HDISHIM_HDCP_VER_2_2;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP2.2 is supported");

        }

    }

    return iRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_ReqBcaps
 * Description :  This API retrieves HDMI Sink BCaps register Information through drivers
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_ReqBcaps(SHIM_HDMI_t *pHdmi,int retrycount)
{
    HDMIHDCPBCaps bcaps;
    int iRetVal;
    uint16_t uiRetryCnt;


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for(uiRetryCnt=0;uiRetryCnt < retrycount ;uiRetryCnt++)
    {
        bcaps.timeOut = 100;
        iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_HDCP_GET_BCAPS, &bcaps);
        if(iRetVal < 0 )
        {
            if(errno == EHOSTUNREACH)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ioctl HDMI_HDCP_GET_BCAPS failed returned EHOSTUNREACH");
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in HDMI_HDCP_GET_BCAPS and Error message :: %s (errno =%d), Retry Count :%u",strerror(errno),errno, uiRetryCnt);
            }
            pHdmi->bcapsRetrieval = false;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_GET_BCAPS Success");
            pHdmi->bcapsRetrieval = true;
            break;
        }
    }

    if(pHdmi->bcapsRetrieval)
    {
#ifdef SHIM_HDMI_DEVICE_DEBUG
        SHIM_HDMI_BCAPS_t *pBCaps_Info;

        pBCaps_Info = &pHdmi->Hdmi_Debug_Info.BCapsInfo;

        /*Extract the Bcaps register information */
        /* NOTE- Bits 2-3 - Reserved */

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_FAST_AUTHENTICATION_BITMASK)
        {
            pBCaps_Info->bFastReAuth =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: supports FAST_REAUTHENTICATION ");
        }
        else
        {
            pBCaps_Info->bFastReAuth = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST_REAUTHENTICATION not supported");
        }

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_HDCP_1_1_FEATURES_BITMASK)
        {
            pBCaps_Info->bHDCP_1_1 =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: HDCP 1.1 Supported");
        }
        else
        {
            pBCaps_Info->bHDCP_1_1 = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: HDCP 1.0 Supported");
        }

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_FAST_TRANSFER_BITMASK)
        {
            pBCaps_Info->bFastTransfer =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST Transfer (400 KHz) supported");
        }
        else
        {
            pBCaps_Info->bFastTransfer = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST Transfer (400 KHz) not supported");
        }

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_READY_KSV_FIFO_BITMASK)
        {
            pBCaps_Info->bReadyKSV_FIFO =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Supports READY, KSV FIFO ");
        }
        else
        {
            pBCaps_Info->bReadyKSV_FIFO = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: doesn't support READY, KSV FIFO ");
        }

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_HDCP_REPEATER_BITMASK)
        {
            pBCaps_Info->bHDCPRepeater =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Reciever is Repeater");
        }
        else
        {
            pBCaps_Info->bHDCPRepeater =FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Reciever is not Repeater");
        }

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_HDMI_RESERVED_BITMASK)
        {
            pBCaps_Info->bHDMISupport =TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports HDMI PROTOCOL");
            pHdmi->bcaps_protocol = HDMI_PROTOCOL_HDMI;
        }
        else
        {
            pBCaps_Info->bHDMISupport = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports DVI PROTOCOL Only");
            pHdmi->bcaps_protocol = HDMI_PROTOCOL_DVI;
        }
#else

        if(bcaps.bcaps & SHIM_HDMI_BCAPS_HDCP_1_1_FEATURES_BITMASK)
        {
#ifdef SHIM_HDMI_HDCP_ENCRYPTION_CONTROL
            pHdmi->hdcp_version = HDMI_SPEC_HDCP_1_1;
            pHdmi->hdcp_enc_signal = HDCP_ENCRYPTION_EESS;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI ---> BCAPS: HDCP 1.1 Supported");
#else

            pHdmi->hdcp_enc_signal = HDCP_ENCRYPTION_OESS;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI ---> BCAPS: HDCP 1.0 only Supported");
#endif
        }
        else
        {

            pHdmi->hdcp_enc_signal = HDCP_ENCRYPTION_OESS;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI ---> BCAPS: HDCP 1.0 Supported");
        }
        if(bcaps.bcaps & SHIM_HDMI_BCAPS_HDMI_RESERVED_BITMASK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports HDMI PROTOCOL");
            pHdmi->bcaps_protocol = HDMI_PROTOCOL_HDMI;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports DVI PROTOCOL Only");
            pHdmi->bcaps_protocol = HDMI_PROTOCOL_DVI;
        }
#endif

    }
    else
    {
        pHdmi->hdcp_enc_signal = HDCP_ENCRYPTION_OESS;
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
        pHdmi->bcaps_protocol = HDMI_PROTOCOL_HDMI;
#endif
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"bcaps protocol :%d",pHdmi->bcaps_protocol);
    return OK;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_ReqBStatus
 * Description :  This API retieves HDMI sink BStatus register information
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_ReqBStatus(SHIM_HDMI_t *pHdmi)
{
    HDMIHDCPBStatus bstatus;
    uint16_t uiRetryCnt;
    int iRetVal;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for(uiRetryCnt=0;uiRetryCnt < SHIM_MAX_HDMI_RETRIES ;uiRetryCnt++)
    {
        bstatus.timeOut = 100;
        iRetVal = HDMI_IOCTL(pHdmi->fd, HDMI_HDCP_GET_BSTATUS, &bstatus);
        if(iRetVal < 0 )
        {
            if(errno == EHOSTUNREACH)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ioctl HDMI_HDCP_GET_BSTATUS failed returned EHOSTUNREACH");
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in HDMI_HDCP_GET_BSTATUS and Error message :: %s (errno =%d), Retry Count :%u",strerror(errno),errno, uiRetryCnt);
            }
            pHdmi->bstatusRetrieval = false;
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_GET_BSTATUS success");
            pHdmi->bstatusRetrieval = true;
            break;
        }
    }
    if(pHdmi->bstatusRetrieval)
    {
#ifdef SHIM_HDMI_DEVICE_DEBUG
        SHIM_HDMI_BSTATUS_t *pBStatus_Info;

        pBStatus_Info = &pHdmi->Hdmi_Debug_Info.BStatusInfo;
        /*Extract the Bcaps register information */

        pBStatus_Info->Dev_Cnt = bstatus.bstatus & SHIM_HDMI_BSTATUS_DEVICE_COUNT_BITMASK;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Attached Down Stream DEVICE_COUNT %u",pBStatus_Info->Dev_Cnt);

        if(bstatus.bstatus & SHIM_HDMI_BSTATUS_MAX_DEVS_EXCEEDED_BITMASK)
        {
            pBStatus_Info->bMax_Dev_Exceeded = TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI BStatus Register:: MAX.Devices Exceeded ");
        }
        else
        {
            pBStatus_Info->bMax_Dev_Exceeded = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStatus Register:: MAX.Devices not Exceeded ");
        }

        pBStatus_Info->CascadeDepth = (bstatus.bstatus & SHIM_HDMI_BSTATUS_DEPTH_BITMASK) >>8;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Cascade DEVICE depth %u",pBStatus_Info->CascadeDepth);
        if(bstatus.bstatus & SHIM_HDMI_BSTATUS_MAX_CASCADE_EXCEEDED_BITMASK)
        {
            pBStatus_Info->bMax_CascadeExceeded = TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI BStatus Register:: MAX. Cascade depth of Repeater Exceeded ");
        }
        else
        {
            pBStatus_Info->bMax_CascadeExceeded = FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStatus Register:: MAX. Cascade depth of Repeater not Exceeded ");
        }

        if(bstatus.bstatus & SHIM_HDMI_BSTATUS_HDMI_MODE_BITMASK)
        {
            pBStatus_Info->bHDMISupport = TRUE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE set");
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
            pHdmi->bRxBStatusHDMImode = TRUE;
#else
            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
#endif
        }
        else
        {
            pBStatus_Info->bHDMISupport = FALSE;
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
            pHdmi->bRxBStatusHDMImode = FALSE;
#endif
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE not set");
        }
#else
        if(bstatus.bstatus & SHIM_HDMI_BSTATUS_HDMI_MODE_BITMASK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE set");
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
            pHdmi->bRxBStatusHDMImode = TRUE;
#else
            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
#endif
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE not set");
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
            pHdmi->bRxBStatusHDMImode = FALSE;
#endif
        }
#endif
    }
    else
    {
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
        pHdmi->protocol = HDMI_PROTOCOL_HDMI; /* Revisit */
#endif
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register Could not be read");
    }
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"HDMI BStatus protocol :%d",pHdmi->protocol);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"HDMI BStatus protocol :%d, RxStatus : %d",pHdmi->protocol,pHdmi->bRxBStatusHDMImode);
#endif

    return OK;
}


static HDI_STATUS SHIM_HDMI_GetPreferredPixelFormat(SHIM_HDMI_t *pHdmi,uint8_t vic,uint8_t *colour_depth,uint8_t *pixel_format)
{
    uint8_t prefered_pixel_format = 0x0;

    /* If eedid retrieval failed then Use the Driver caps alone */
    if (pHdmi->edidRetrieval == false || pHdmi->eedid_preference == false)
    {
        *colour_depth = HDMI_COLOUR_DEPTH_8;
         prefered_pixel_format = 0;
    }
    else
    {
        do
        {
            if (*colour_depth & HDMI_COLOUR_DEPTH_16)
            {
                prefered_pixel_format = (pHdmi->drv_pixelformats[vic].bit16PixFmts & pHdmi->eedid_vic[vic].bit16PixFmts);
                if (prefered_pixel_format == 0)
                {
                    *colour_depth &= (~HDMI_COLOUR_DEPTH_16);
                }
                else
                {
                    *colour_depth = HDMI_COLOUR_DEPTH_16;
                    break;
                }
            }

            if (*colour_depth & HDMI_COLOUR_DEPTH_12)
            {
                prefered_pixel_format = (pHdmi->drv_pixelformats[vic].bit12PixFmts & pHdmi->eedid_vic[vic].bit12PixFmts);
                if (prefered_pixel_format == 0)
                {
                    *colour_depth &= (~HDMI_COLOUR_DEPTH_12);
                }
                else
                {
                    *colour_depth = HDMI_COLOUR_DEPTH_12;
                    break;
                }
            }
            if (*colour_depth & HDMI_COLOUR_DEPTH_10)
            {
                prefered_pixel_format = (pHdmi->drv_pixelformats[vic].bit10PixFmts & pHdmi->eedid_vic[vic].bit10PixFmts);
                if (prefered_pixel_format == 0)
                {
                    *colour_depth &= (~HDMI_COLOUR_DEPTH_10);
                }
                else
                {
                    *colour_depth = HDMI_COLOUR_DEPTH_10;
                    break;
                }
            }

            if (*colour_depth & HDMI_COLOUR_DEPTH_8)
            {
                prefered_pixel_format = (pHdmi->drv_pixelformats[vic].bit8PixFmts & pHdmi->eedid_vic[vic].bit8PixFmts);
                if (prefered_pixel_format == 0)
                {
                    *colour_depth &= (~HDMI_COLOUR_DEPTH_8);
                }
                else
                {
                    *colour_depth = HDMI_COLOUR_DEPTH_8;
                    break;
                }

            }
        }while(0);
    }

    if ((*colour_depth !=0 ) && (prefered_pixel_format !=0))
    {
        if (prefered_pixel_format & HDMI_PIXEL_FORMAT_YCbCr444)
        {
            *pixel_format = HDMI_PIXEL_FORMAT_YCbCr444;
        }
        else if (prefered_pixel_format & HDMI_PIXEL_FORMAT_YCbCr422)
        {
            *pixel_format = HDMI_PIXEL_FORMAT_YCbCr422;
        }
        else if (prefered_pixel_format & HDMI_PIXEL_FORMAT_YCbCr420)
        {
            *pixel_format = HDMI_PIXEL_FORMAT_YCbCr420;
        }
        else
        {
            *pixel_format = HDMI_PIXEL_FORMAT_RGB;
        }
        return OK;
    }
    else
    {
        if(pHdmi->resolution.vertical >= 2160)
        {
            /* Based on driver capability. Currently disabled because of driver issue. */
 #if 0
            if (pHdmi->resolution.scan_rate >= 5000)
            {
                if (pHdmi->drv_pixelformats[vic].bit8PixFmts & HDMI_PIXEL_FORMAT_YCbCr420)
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr420;
                }
                else
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr422;
                }
            }
            else
            {
                if (pHdmi->drv_pixelformats[vic].bit8PixFmts & HDMI_PIXEL_FORMAT_YCbCr422)
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr422;
                }
                else if (pHdmi->drv_pixelformats[vic].bit8PixFmts & HDMI_PIXEL_FORMAT_YCbCr444)
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr444;
                }
                else
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_RGB;
                }
            }
#else

            if (pHdmi->resolution.scan_rate >= 5000)
            {
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr420;
                }
            }
            else
            {
                {
                    *pixel_format = HDMI_PIXEL_FORMAT_YCbCr422;
                }
            }

#endif
        }
        else
        {
            *pixel_format = HDMI_PIXEL_FORMAT_RGB;

        }

       *colour_depth = HDMI_COLOUR_DEPTH_8;

        return OK;
    }
}

/******************************************************************************
 * Function    :  SHIM_HDMI_SetStandbyModeStatus
 * Description :  This API sets the HDMI Standby Mode status
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
                  bStdbyMode -> Falg to set the current HDMI standby mode status
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_SetStandbyModeStatus(SHIM_HDMI_t *pHdmi, bool bStdbyMode)
{
    UBYTE os_err = 0;

    OSSemPend(pHdmi->phdmiStbySem,OS_NO_TIMEOUT,& os_err);

    pHdmi->hdmi_standby = bStdbyMode;

    OSSemPost(pHdmi->phdmiStbySem);

/* to fix the warning type [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
    return OK;
#endif

}

/******************************************************************************
 * Function    :  SHIM_HDMI_SetResolution
 * Description :  This API configure HDMI device with specific resolution
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_SetResolution(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal = OK;
    int rv = -1;
    HDI_HDMI_VSI_CONFIG vsi_config = {0};
    HDMIPixelFormatAndColourDepth ColourDetail = {0};

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY ,"Setting Resolution of HDMI Device");

    if(pHdmi->status.powered && pHdmi->status.attached)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VIDEO CODE = %d\n",pHdmi->video_code);
        rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_VIDEO_CODE, &pHdmi->video_code);
        if(rv < 0)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_VIDEO_CODE  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
            /* usRetVal = NOT_OK; */ /* ignore the error */
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_VIDEO_CODE %d",pHdmi->video_code);
        }

        /*CSP no:CS7528004 => As per Broadcom suggestion and HDMI Spec, for 4kp30Hz/25Hz/24Hz we have to call VSI Frame to set the Extended video code
              information after HDMI_SET_VIDEO_CODE, only after this we have to set the  HDMI_SET_ASPECT_RATIO and HDMI_SET_PIXEL_FORMAT_AND_COLOUR_DEPTH
              information otherwise we set this information to the previous resolution and the driver will misbehave. */
        if (pHdmi->video_code == 0)
        {
            /* Send the Ext Video code on VSI Infoframe */

            vsi_config.hdmi_video_format = HDI_HDMI_EXTENDED_VIDEO_FORMAT;
            vsi_config.hdmi_vic = pHdmi->ExtVideoCode;
            rv = SHIM_ConfigureVSI(pHdmi,&vsi_config);

            if(rv==OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_ConfigureVSI success");
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_ConfigureVSI failed");
                usRetVal = NOT_OK;
            }
        }
        else
        {
            /* reverting back is not needed as we would stop the HDMI for resolution change anyway */
        }

        rv =  SHIM_HDMISetAspectratio(pHdmi);
        if(rv==OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SetAspectratio success");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SetAspectratio failed");
            usRetVal = NOT_OK;
        }
        if(pHdmi->hdmi_state == HDMI_READY)
        {
            if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
            {

                ColourDetail.bitsPerComponent = pHdmi->colourDepth;
                ColourDetail.pixelFormat = pHdmi->pixelFormat;

                rv = HDMI_IOCTL (pHdmi->fd,HDMI_SET_PIXEL_FORMAT_AND_COLOUR_DEPTH,&ColourDetail);

            }
            else
            {
                rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_PIXEL_FORMAT, &pHdmi->pixelFormat);
            }
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_PIXEL_FORMAT  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_PIXEL_FORMAT %02X , ColourDepth %#x",pHdmi->pixelFormat,pHdmi->colourDepth);
            }

            rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_COLORIMETRY, &pHdmi->colorimetry);
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_COLORIMETRY  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_COLORIMETRY %02X\n",pHdmi->colorimetry.colorimetry);
            }
        }

    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," usRetVal = %u",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_Configure
 * Description :  This API will retrieve the HDMI sink information and configure the device with specific resolution,
 *      aspect ratio,video code and calorimetry then it starts the HDMI device
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 *                opMode ->if standby out transistion TRUE else FALSE
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/
#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
static HDI_STATUS SHIM_HDMI_Configure(SHIM_HDMI_t *pHdmi, BOOLEAN opMode)
#else
static HDI_STATUS SHIM_HDMI_Configure(SHIM_HDMI_t *pHdmi)
#endif
{
    HDI_STATUS usRetVal = OK;
    int rv;
    HDI_HDMI_VSI_CONFIG vsi_config = {0};
    Dimension dimension;
    SHIM_SCAN_PARAM scan_param;
    HDMIPixelFormatAndColourDepth ColourDetail = {0};

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Configuring HDMI device");
#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_HDMI_Configure opMode %d",opMode);
#endif
    do
    {
        if(pHdmi->hdmi_state == HDMI_AV_RUNNING)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI is already in running state and Returning OK");
            usRetVal = OK;
            break;
        }

        if(pHdmi->hdmi_state >= HDMI_ATTACHED)
        {
            rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                if(pHdmi->status.attached && pHdmi->status.powered)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_CONNECTION_STATUS  Success");
                    pHdmi->hdmi_state = HDMI_READY;
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
                    pHdmi->bstatusRetrieval =FALSE;
                    pHdmi->bcapsRetrieval =FALSE;
#endif
                    SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                    pHdmi->running = false;
                    usRetVal = OK;
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_CONNECTION_STATUS  not powered/attached");
                    usRetVal = NOT_OK;
                    break;
                }
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
                usRetVal = SHIM_HDMI_ReqBcaps(pHdmi,MAX_HDMI_RETRIES);
                if(usRetVal != OK)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in Retrieving BCAPS");
                }

                usRetVal = SHIM_HDMI_ReqBStatus(pHdmi);
                if(usRetVal != OK)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in Retrieving BSTATUS");
                }
#endif  /* SHIM_HDMI_HDCP_CTS_COMPLIANCE */

                usRetVal = SHIM_HDMI_ReadSinkEEDID(pHdmi);
                if(usRetVal != OK)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in Retrieving HdmiSinkEEDID");
                    /* Continue even if the EDID Retrieval failed */
                   usRetVal = OK;
                }
#ifdef SHIM_HDMI_CEC_SUPPORT
                if(pHdmi->edidRetrieval)
                {
                    f_is_cec_logical_address_set = FALSE;
                }
#endif
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
                if(!pHdmi->bcapsRetrieval)
                {
                    if(!pHdmi->edidRetrieval)
                    {
                        pHdmi->protocol = HDMI_PROTOCOL_DVI;
                    }
                    else
                    {
                        if(pHdmi->edid_interface == DVI_DIGITAL_INTERFACE)
                        {
                            /* Audio and Infoframes shall not be transmitted */
                            pHdmi->protocol = HDMI_PROTOCOL_DVI;
                        }
                        else
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCaps failed, but EDID supports audio, hence selecting HDMI protocol");
                            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
                        }
                    }
                }
                else
                {
                    /* BCAPS Retrieved */
                    switch(pHdmi->bcaps_protocol)
                    {
                        case HDMI_PROTOCOL_DVI:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCAPS protocol = DVI");
                            pHdmi->protocol = HDMI_PROTOCOL_DVI;
                            if(pHdmi->edidRetrieval)
                            {
                                /* Use video configuration parameters specified in EDID */
                            }
                            else
                            {
                                /* Use standar video configuration parameters */
                            }
                            break;
                        case HDMI_PROTOCOL_HDMI:
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCAPS protocol = HDMI");
                            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
                            break;
                        default:
                            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
                    }

                    if(pHdmi->edidRetrieval)
                    {
                        if(pHdmi->edid_interface == DVI_DIGITAL_INTERFACE)
                        {
                            /* Audio and Infoframes shall not be transmitted */
                            pHdmi->protocol = HDMI_PROTOCOL_DVI;
                        }
                        else
                        {
                            pHdmi->protocol = HDMI_PROTOCOL_HDMI;
                        }
                    }
                }


#else

                if(!pHdmi->edidRetrieval || pHdmi->edid_interface == DVI_DIGITAL_INTERFACE)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EEDID retrieval failed or EEDID does not have VSDB IEEE identifier, So checking for bcaps");
                    usRetVal = SHIM_HDMI_ReqBcaps(pHdmi,SHIM_MAX_HDMI_RETRIES);
                    if(usRetVal != OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in Retrieving BCAPS");
                    }
                    else if (pHdmi->bcapsRetrieval)
                    {
                        switch(pHdmi->bcaps_protocol)
                        {
                            case HDMI_PROTOCOL_DVI:
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCAPS protocol = DVI");
                                pHdmi->protocol = HDMI_PROTOCOL_DVI;
                                                 break;
                            case HDMI_PROTOCOL_HDMI:
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCAPS protocol = HDMI");
                                pHdmi->protocol = HDMI_PROTOCOL_HDMI;

                                break;
                            default:
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Setting the default protocol = DVI");
                                pHdmi->protocol = HDMI_PROTOCOL_DVI;
                        }
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BCAPS not read , selected protocol = DVI");
                        pHdmi->protocol = HDMI_PROTOCOL_DVI;
                    }
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EDID is retrieved and the sink/TV is HDMI capable");
                    pHdmi->protocol = HDMI_PROTOCOL_HDMI;
                }


#endif /* SHIM_HDMI_HDCP_CTS_COMPLIANCE */

                SHIM_GetBlenderDimension(pHdmi->attachments.blenderId,&dimension,&scan_param);

                pHdmi->resolution.horizontal = dimension.width;
                pHdmi->resolution.vertical = dimension.height;
                pHdmi->resolution.scan_rate = scan_param.scan_rate;
                pHdmi->scan_mode = scan_param.scan_mode;


                usRetVal = SHIM_HDMI_ReqVideoCode(pHdmi,AR16_9);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReqVideoCode returned %u", usRetVal);
                    break;
                }


                if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
                {

                    pHdmi->colourDepth = HDMI_COLOUR_DEPTH_8 | HDMI_COLOUR_DEPTH_10;

                    usRetVal = SHIM_HDMI_GetPreferredPixelFormat(pHdmi,pHdmi->vic_cea861,
                                                &pHdmi->colourDepth,&pHdmi->pixelFormat);

                    if (usRetVal == NOT_OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Supported Pixel format for this resolution ");
                        usRetVal = NOT_OK;
                        break;
                    }
                    ColourDetail.bitsPerComponent = pHdmi->colourDepth;
                    ColourDetail.pixelFormat = pHdmi->pixelFormat;
                }

                /* Based on the current resolution, protocol, pixelformat, colour depth, set the Colorimetry */
                usRetVal = SHIM_HDMI_ReqColorimetry(pHdmi);
                if (usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReqColorimetry failed Protocol : %d, Colorimetry : %d",
                            pHdmi->protocol,pHdmi->colorimetry.colorimetry);
                }

                if((pHdmi->status.powered && pHdmi->status.attached)
                      && (usRetVal == OK ))
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VIDEO CODE = %d",pHdmi->video_code);
                    OSTimeDly(50);


                    rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_VIDEO_CODE, &pHdmi->video_code);
                    if(rv < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_VIDEO_CODE  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                        /* usRetVal = NOT_OK;
                        break; */
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_VIDEO_CODE %d",pHdmi->video_code);
                    }

                    if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
                    {
                        rv = HDMI_IOCTL (pHdmi->fd,HDMI_SET_PIXEL_FORMAT_AND_COLOUR_DEPTH,&ColourDetail);
                    }
                    else
                    {
                        rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_PIXEL_FORMAT, &pHdmi->pixelFormat);
                    }


                    if(rv < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_PIXEL_FORMAT  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                        usRetVal = NOT_OK;
                        break;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_PIXEL_FORMAT %02X  ColourDepth: %#x",pHdmi->pixelFormat, pHdmi->colourDepth);
                    }

                    rv = HDMI_IOCTL (pHdmi->fd, HDMI_SET_COLORIMETRY, &pHdmi->colorimetry);
                    if(rv < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_COLORIMETRY  ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                        usRetVal = NOT_OK;
                        break;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_COLORIMETRY %02X",pHdmi->colorimetry.colorimetry);
                    }

                    rv =  SHIM_HDMISetAspectratio(pHdmi);
                    if(rv == OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SetAspectratio success ");
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SetAspectratio failed");
                        usRetVal = NOT_OK;
                        break;
                    }

                    if (pHdmi->video_code == 0)
                    {
                        /* Send the Ext Video code on VSI Infoframe */

                        vsi_config.hdmi_video_format = HDI_HDMI_EXTENDED_VIDEO_FORMAT;
                        vsi_config.hdmi_vic = pHdmi->ExtVideoCode;
                        rv = SHIM_ConfigureVSI(pHdmi,&vsi_config);
                        if(rv==OK)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_ConfigureVSI success");
                        }
                        else
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_ConfigureVSI failed");
                            usRetVal = NOT_OK;
                        }
                    }

#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
                    if(opMode == FALSE)
#endif
                    {
                        OSTimeDly(40);
                        rv = HDMI_IOCTL (pHdmi->fd, HDMI_START, pHdmi->protocol);
                        if(rv == -1)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_START ioctl failed, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                            usRetVal = NOT_OK;
                            break;
                        }
                        else
                        {
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                            if(SHIMPanoramaUpdateParam(PAN_PARAM_B_HDMI_IS_SUPPORTED,SHIM_HDMI_DEVICE_0,(void *)(&pHdmi->protocol))==OK)
                            {
                               HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                            }
                            else
                            {
                               HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                            }
#endif
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_START protocol = %d (DVI = 1, HDMI = 2)",pHdmi->protocol);
                            pHdmi->running = true;
                            pHdmi->hdmi_state = HDMI_AV_RUNNING;
                            pHdmi->hdcp_state = HDCP_DISABLED;

                            SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                            SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
#ifdef SHIM_HDMI_CEC_SUPPORT
                            if(g_hdmicec.cecEnable == TRUE)
                            {
#ifndef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," CEC ==> New physical address detected: %x.%x.%x.%x ",
                                                      ((pHdmi->cec_src_physical_addr[0] & 0xF0u) >> 4),
                                                       (pHdmi->cec_src_physical_addr[0] & 0x0Fu),
                                                      ((pHdmi->cec_src_physical_addr[1] & 0xF0u) >> 4),
                                                       (pHdmi->cec_src_physical_addr[1] & 0x0Fu));

                                sleep(2);
                                SHIM_HDMICecSetLogicalAddrAndReportPhyAddr();
                                f_is_cec_logical_address_set = TRUE;
#endif /* SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP */
                            }
#endif /* SHIM_HDMI_CEC_SUPPORT */
                        }
                    }
                }
#ifdef SHIM_HDMI_STANDBY_SUPPORTED
                if(pHdmi->hdmi_standby)
                {
                    rv = HDMI_IOCTL(pHdmi->fd, HDMI_STOP,NULL);
                    if(rv < 0)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to stop HDMI, rv = %d, Error message :: %s (errno = %d)", rv,strerror(errno),errno);
                        usRetVal = NOT_OK;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_STOP Success");
                        pHdmi->hdmi_state = HDMI_READY;
                        pHdmi->running = FALSE;
                        pHdmi->hdcp_state = HDCP_NONE;
                        SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                        SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                    }
                    pHdmi->isHDMIStopped =TRUE;
                }
#endif
            }

        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cannot configure HDMI as hdmi_state = %d",pHdmi->hdmi_state);
        }

    }while(0);

    if (OK != usRetVal)
    {
        pHdmi->presence = FALSE;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Reseting the HDMI Presence flag");
    }


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," usRetVal = %u",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_ReqVideoCode
 * Description :  This API extracts the video code based on the specified resolution, aspect ratio and scan mode
 * Inputs      :  pHdmi       -> pointer to global HDMI device instance data structure and which provides inputs like hdmi version and resolution
 *                aratio      -> Aspect ratio
 * Ouputs      :  Video code derived from the inputs and global HDMI data structure updated with the same
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_HDMI_ReqVideoCode(SHIM_HDMI_t *pHdmi, ASPECT_RATIOS aratio)
{
    HDI_STATUS usRetVal = OK;
    HD_RESOLUTION *pResolution;
    VIDEO_SCAN_MODE scan_mode;
    uint8_t video_code;
    HDI_HDMI_VIC ext_video_code = 0xFF;
    uint8_t vic_cea861 = 0;

    pResolution = &pHdmi->resolution;
    scan_mode = pHdmi->scan_mode;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"SHIM_HDMI_ReqVideoCode: horizontal=%u, vertical=%u, scan_rate=%u, scan_mode=%d, aspect_ratio =%d ",
         pResolution->horizontal, pResolution->vertical, pResolution->scan_rate, scan_mode, aratio);


    switch(pResolution->scan_rate)
    {
    case FREQ_5994:
    case FREQ_60:
        if(scan_mode == PROGRESSIVE)
        {
            switch(aratio)
            {
            case AR4_3:
                if((pResolution->horizontal == 640) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_640x480_P_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_720x480_P_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 240) )
                {
                    video_code = HD_VID_CODE_720x240_P_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 240) )
                {
                    video_code = HD_VID_CODE_1140x240_P_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 240))
                {
                    video_code = HD_VID_CODE_2880x240_P_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_1440x480_P_5994_60_AR4_3;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            case AR16_9:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_720x480_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1280) && (pResolution->vertical == 720))
                {
                    video_code = HD_VID_CODE_1280x720_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 240))
                {
                    video_code = HD_VID_CODE_720x240_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 240))
                {
                    video_code = HD_VID_CODE_1140x240_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 240))
                {
                    video_code = HD_VID_CODE_2880x240_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_1440x480_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080))
                {
                    video_code = HD_VID_CODE_1920x1080_P_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 3840) && (pResolution->vertical == 2160))
                {
                    video_code = HD_VID_CODE_3840x2160_P_5994_60_AR16_9;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            default:
                video_code = HD_VID_CODE_OTHER;
                break;
            }

        }
        else if(scan_mode == INTERLACED)
        {
            switch(aratio)
            {
            case AR4_3:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_720x480_I_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_1140x480_I_5994_60_AR4_3;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_2880x480_I_5994_60_AR4_3;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            case AR16_9:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_720x480_I_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080))
                {
                    video_code = HD_VID_CODE_1920x1080_I_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_1140x480_I_5994_60_AR16_9;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 480))
                {
                    video_code = HD_VID_CODE_2880x480_I_5994_60_AR16_9;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            default:
                video_code = HD_VID_CODE_OTHER;
                break;
            }
        }
        else
        {
            video_code = HD_VID_CODE_OTHER;
        }

        break;
    case FREQ_50:

        if(scan_mode == PROGRESSIVE)
        {
            switch(aratio)
            {
            case AR4_3:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_720x576_P_50_AR4_3;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_720x288_P_50_AR4_3;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_1440x288_P_50_AR4_3;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_1440x576_P_50_AR4_3;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_2880x288_P_50_AR4_3;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            case AR16_9:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_720x288_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_720x576_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 1280) && (pResolution->vertical == 720))
                {
                    video_code = HD_VID_CODE_1280x720_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_1440x288_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 288))
                {
                    video_code = HD_VID_CODE_2880x288_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 1440) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_1440x576_P_50_AR16_9;
                }
                else if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080))
                {
                    video_code = HD_VID_CODE_1920x1080_P_50_AR16_9;
                }
                else if ((pResolution->horizontal == 3840) && (pResolution->vertical == 2160))
                {
                    video_code = HD_VID_CODE_3840x2160_P_50_AR16_9;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            default:
                video_code = HD_VID_CODE_OTHER;
                break;
            }

        }
        else if(scan_mode == INTERLACED)
        {
            switch(aratio)
            {
            case AR4_3:
                if((pResolution->horizontal == 720) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_720x576_I_50_AR4_3;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_1440x576_I_50_AR4_3;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_2880x576_I_50_AR4_3;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }
                break;
            case AR16_9:
                if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080))
                {
                    video_code = HD_VID_CODE_1920x1080_I_50_AR16_9;
                }
                else if((pResolution->horizontal == 720) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_720x576_I_50_AR16_9;
                }
                else if((pResolution->horizontal == 1140) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_1440x576_I_50_AR16_9;
                }
                else if((pResolution->horizontal == 2880) && (pResolution->vertical == 576))
                {
                    video_code = HD_VID_CODE_2880x576_I_50_AR16_9;
                }
                else
                {
                    video_code = HD_VID_CODE_OTHER;
                }

                break;
            default:
                video_code = HD_VID_CODE_OTHER;
                break;
            }
        }
        else
        {
            video_code = HD_VID_CODE_OTHER;
        }
        break;
    case FREQ_2398:
    case FREQ_24:
        if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = HD_VID_CODE_1920x1080_P_2397_24_AR16_9;
        }
        else if ((pResolution->horizontal == 3840) && (pResolution->vertical == 2160) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = 0; /*HD_VID_CODE_3840x2160_P_2398_24_AR16_9 */
            ext_video_code = HDI_HDMI_VIC_4Kx2K_24Hz;
            vic_cea861 = HD_VID_CODE_3840x2160_P_2398_24_AR16_9;
        }
        else
        {
            video_code = HD_VID_CODE_OTHER;
        }
        break;
    case FREQ_25:
        if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = HD_VID_CODE_1920x1080_P_25_AR16_9;
        }
        else if ((pResolution->horizontal == 3840) && (pResolution->vertical == 2160) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = 0; /*HD_VID_CODE_3840x2160_P_25_AR16_9 */
            ext_video_code = HDI_HDMI_VIC_4Kx2K_25Hz;
            vic_cea861 = HD_VID_CODE_3840x2160_P_25_AR16_9;
        }
        else
        {
            video_code = HD_VID_CODE_OTHER;
        }
        break;
    case FREQ_2997:
    case FREQ_30:
        if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = HD_VID_CODE_1920x1080_P_2997_30_AR16_9;
        }
        else if ((pResolution->horizontal == 3840) && (pResolution->vertical == 2160) &&
           (aratio == AR16_9) && (scan_mode == PROGRESSIVE))
        {
            video_code = 0; /* HD_VID_CODE_3840x2160_P_2997_30_AR16_9 */
            ext_video_code = HDI_HDMI_VIC_4Kx2K_30Hz;
            vic_cea861 = HD_VID_CODE_3840x2160_P_2997_30_AR16_9;
        }
        else
        {
            video_code = HD_VID_CODE_OTHER;
        }
        break;
    default:
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"no other match");
        video_code = HD_VID_CODE_OTHER;
        usRetVal = HARDWARE_RESTRICTION;
        break;
    }

    pHdmi->video_code = video_code;
    pHdmi->ExtVideoCode = ext_video_code;
    if (video_code != 0)
    {
        vic_cea861 = video_code;
    }
    pHdmi->vic_cea861 = vic_cea861;


   HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"  Video code :%u and Retuen value :%u",pHdmi->video_code,usRetVal);
   return usRetVal;

}

/******************************************************************************
 * Function    :  SHIM_HDMI_ReqColorimetry
 * Description :  This API extracts the colorimetry based on the specified resolution and scan mode
 * Inputs      :  pHdmi       -> pointer to global HDMI device instance data structure and which provides inputs like hdmi version and resolution
 * Ouputs      :  Colotimetry derived from the inputs and global HDMI data structure updated with the same
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMI_ReqColorimetry(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal = OK;
    HDMIColorimetry hd_colorimetry;
    HD_RESOLUTION *pResolution;

    pResolution = &pHdmi->resolution;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"HDMI version :%u Colorimetry: horizontal=%u, vertical=%u, scan_rate=%u ",pHdmi->hdmi_version,
         pResolution->horizontal, pResolution->vertical, pResolution->scan_rate);

    memset (&hd_colorimetry, '\0',sizeof(hd_colorimetry));

    if((pHdmi->protocol == HDMI_PROTOCOL_DVI) || (pHdmi->pixelFormat == HDMI_PIXEL_FORMAT_RGB))
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_ReqColorimetry: HDMI COLORIMETRY SET TO NONE for protocol:%d, Pixelformat : %#x\n",pHdmi->protocol,pHdmi->pixelFormat);
        hd_colorimetry.colorimetry=HDMI_COLORIMETRY_NONE;
    }
    else
    {

        switch(pResolution->vertical)
        {
        case 480:
        case 576:
        case 288:
        case 240:
            if ((pHdmi->drv_xtd_colorimetry & pHdmi->eedid_colorimetry) & SHIM_HDMI_COLORIMETRY_XVCC601)
            {
                hd_colorimetry.colorimetry= HDMI_COLORIMETRY_EXTENDED;
                hd_colorimetry.extendedColorimetry = HDMI_EXTENDED_COLORIMETRY_XVCC601;
            }
            else
            {
                hd_colorimetry.colorimetry = HDMI_COLORIMETRY_SMPTE_170M;
            }
            break;
        case 1080:
        case 720:
            if ((pHdmi->drv_xtd_colorimetry & pHdmi->eedid_colorimetry) & SHIM_HDMI_COLORIMETRY_XVCC709)
            {
                hd_colorimetry.colorimetry= HDMI_COLORIMETRY_EXTENDED;
                hd_colorimetry.extendedColorimetry = HDMI_EXTENDED_COLORIMETRY_XVCC709;
            }
            else
            {
                hd_colorimetry.colorimetry = HDMI_COLORIMETRY_ITU_709;
            }
            break;
        case 2160:
            if ((pHdmi->colourDepth & ( HDMI_COLOUR_DEPTH_10 | HDMI_COLOUR_DEPTH_12) ) &&
                 ((pHdmi->drv_xtd_colorimetry & pHdmi->eedid_colorimetry) & SHIM_HDMI_COLORIMETRY_BT2020CYCC))
            {
                hd_colorimetry.colorimetry= HDMI_COLORIMETRY_EXTENDED;
                hd_colorimetry.extendedColorimetry = HDMI_EXTENDED_COLORIMETRY_BT2020CYCC;
            }
            else if ((pHdmi->colourDepth & ( HDMI_COLOUR_DEPTH_10 | HDMI_COLOUR_DEPTH_12) ) &&
                ((pHdmi->drv_xtd_colorimetry & pHdmi->eedid_colorimetry) & SHIM_HDMI_COLORIMETRY_BT2020YCC))
            {
                hd_colorimetry.colorimetry= HDMI_COLORIMETRY_EXTENDED;
                hd_colorimetry.extendedColorimetry = HDMI_EXTENDED_COLORIMETRY_BT2020YCC;
            }
            else if ((pHdmi->drv_xtd_colorimetry & pHdmi->eedid_colorimetry) & SHIM_HDMI_COLORIMETRY_XVCC709)
            {
                hd_colorimetry.colorimetry= HDMI_COLORIMETRY_EXTENDED;
                hd_colorimetry.extendedColorimetry = HDMI_EXTENDED_COLORIMETRY_XVCC709;
            }
            else
            {
                hd_colorimetry.colorimetry = HDMI_COLORIMETRY_ITU_709;
            }
            break;
        default:
            hd_colorimetry.colorimetry = HDMI_COLORIMETRY_NONE;
            break;
        }
    }


    pHdmi->colorimetry = hd_colorimetry;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u  Colorimetry : %#x  ExtendedColorimetry : %#x",usRetVal,
                                                            hd_colorimetry.colorimetry,hd_colorimetry.extendedColorimetry);
    return usRetVal;
}


/******************/
/* HDTV Functions */
/******************/

/******************************************************************************
 * Function    :  SHIM_HDMI_ReservePort
 * Description :  This API Enable or disable HDMI Port. i.e. It configure and start HDMI port when it is enabled the port
 *      and stops HDMI device when it is disabled
 * Inputs      :  reserve     -> Flag to start or stop the HDMI device
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_ReservePort (BOOLEAN reserve)
{
    HDI_STATUS usRetVal = OK;
    SHIM_HDMI_t *pHdmi=NULL;
    UBYTE os_err;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"reserve=%d",reserve);

    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
        usRetVal=NOT_OK;
        return usRetVal;
    }
    do
    {
        if(reserve == TRUE)
        {
            if(!pHdmi->presence)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI cable is  not plugged");
                usRetVal = NOT_OK;
                break;
            }
#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
            usRetVal = SHIM_HDMI_Configure(pHdmi, FALSE);
#else
            usRetVal = SHIM_HDMI_Configure(pHdmi);
#endif
            if ( usRetVal != OK )
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Configure Failed and returned %u",usRetVal);
            }
#ifdef SHIM_HDMI_CEC_SUPPORT
#ifdef FEATURE_OPEN_APP_SUPPORT
/* During physical removal and reconnection of HDMI cable (hotplug event),
   send CEC wake commands in Normal Mode for IVP projects only */
            if(f_operatingMode == NORMAL_MODE)
            {
                SHIM_hdmiCEC_standby(FALSE);
            }
#endif
#endif
        }
        else
        {
            if(pHdmi->running == true)
            {
                if (pHdmi->hdmi_state == HDMI_AV_RUNNING)
                {
                    bool bReatainHDCPEncrytionFlag = FALSE;
                    usRetVal =SHIM_HDMI_Stop(pHdmi, bReatainHDCPEncrytionFlag);
                    if(usRetVal != OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed");
                    }
                }
                pHdmi->running = false;
                pHdmi->presence = false;
                pHdmi->hdmi_state = HDMI_READY;
                pHdmi->hdcp_state = HDCP_NONE;

                SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);

                pHdmi->hdcpEnabled = false;
                usRetVal = OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI cable is not plugged");
                usRetVal = OK;
            }

            if(pHdmi->isHDMIStopped)
            {
                /* If the Client stopped HDMI device during standby before then clearing the flag while disabling port */
                pHdmi->isHDMIStopped = FALSE;
            }

        }
    }while(FALSE);

    OSSemPost(pHdmi->pSem);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Return Status %u",usRetVal);

    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_SetHDResolution
 * Description :  This API applies the specified resolution on HDMI sink through the device
 * Inputs      :  pResolution -> pointer to the resolution structure to be applied
 *                scan_mode   -> mode of video scan
 *                uiHdStandard-> >HD Standard
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_SetHDResolution (HD_RESOLUTION *pResolution, VIDEO_SCAN_MODE scan_mode)
{

    HDI_STATUS usRetVal = NOT_OK;
    SHIM_HDMI_t *pHdmi=NULL;
    ASPECT_RATIOS aratio;
    HDMIColorimetry hdmi_current_colorimetry;/* local variable for storing existing colorimetry */
    uint8_t hdmi_current_pixelformat;
    uint8_t hdmi_current_colour_depth;
    uint8_t hdmi_current_videocode;/* local variable for storing existing videocode */
    uint8_t hdmi_current_ext_vid_code;
    uint8_t hdmi_current_vic_cea861;
    int blender_id;
    UBYTE os_err;
    bool bReatainHDCPEncrytionFlag;
    bool bAuthStart;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Resolution: horizontal=%u, vertical=%u, scan_rate=%u",  pResolution->horizontal, pResolution->vertical, pResolution->scan_rate);
    do
    {

        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }
        if(pHdmi->presence == true)
        {
            hdmi_current_videocode = pHdmi->video_code;/*Updating the local variables with old videocode and colorimetry values*/
            hdmi_current_vic_cea861 = pHdmi->vic_cea861;
            hdmi_current_ext_vid_code = pHdmi->ExtVideoCode;
            hdmi_current_colorimetry = pHdmi->colorimetry;
            hdmi_current_pixelformat = pHdmi->pixelFormat;
            hdmi_current_colour_depth = pHdmi->colourDepth;
            pHdmi->resolution = *pResolution;
            pHdmi->scan_mode = scan_mode;

            /* Revisit the following to eliminate Hdrd coding -MSRAM */
            aratio = AR16_9; /* HDTV */
            /*
            usRetVal = getVideoAspectRatio(decoder, &aratio);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetHDResolutionXt: GetHDVideoCode returned %u\n", usRetVal));
                usRetVal = NOT_OK;
            }
            */

            usRetVal = SHIM_HDMI_ReqVideoCode(pHdmi,aratio);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReqVideoCode returned %u", usRetVal);
                usRetVal = NOT_OK;
                OSSemPost(pHdmi->pSem);
                break;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_HDMI_ReqVideoCode returned VIDEO CODE = %d",pHdmi->video_code);
            }

            if (hdmi_current_vic_cea861 == pHdmi->vic_cea861)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Requested resolution is same as current resolution. Hence returning OK");
                usRetVal = OK;
                OSSemPost(pHdmi->pSem);
                break;
            }

            if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
            {
                pHdmi->colourDepth =  HDMI_COLOUR_DEPTH_8 | HDMI_COLOUR_DEPTH_10 ;

                usRetVal = SHIM_HDMI_GetPreferredPixelFormat(pHdmi,pHdmi->vic_cea861,&pHdmi->colourDepth,&pHdmi->pixelFormat);

                if (usRetVal == NOT_OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Supported Pixel format for this resolution ");
                }
            }


            /* Based on the resolution, protocol, Colourdepth and Pixel format - select the colorimetry */
            usRetVal = SHIM_HDMI_ReqColorimetry(pHdmi);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReqColorimetry returned %u", usRetVal);
                usRetVal = NOT_OK;
                OSSemPost(pHdmi->pSem);
                break;
            }

            blender_id=pHdmi->attachments.blenderId;

            /* Need to revisit to avoid stop and Start HDMI to change the resolution -MSRAM*/
            /* Restart HDCP authentication after setting the resolution if HDCP authentication/encryption is already enabled,
            * Need to retain HDCP encryption Flag
            */
            bReatainHDCPEncrytionFlag = TRUE;

            usRetVal = SHIM_HDMI_Stop(pHdmi, bReatainHDCPEncrytionFlag);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed with retval=%d",usRetVal);
                pHdmi->video_code=hdmi_current_videocode;/*reverting back the video code and colorimetry settings to existing values if HDMI stop fails */
                pHdmi->vic_cea861 = hdmi_current_vic_cea861;
                pHdmi->ExtVideoCode = hdmi_current_ext_vid_code;
                pHdmi->colorimetry=hdmi_current_colorimetry;
                pHdmi->pixelFormat = hdmi_current_pixelformat;
                pHdmi->colourDepth = hdmi_current_colour_depth;
                OSSemPost(pHdmi->pSem);
                return usRetVal;
            }
            pHdmi->running=FALSE;
            OSTimeDly(25);
            usRetVal = SHIM_HDMI_SetResolution(pHdmi);
            if(usRetVal == OK)
            {

                OSTimeDly(2); /* Revisit and remove if is not needed */

                /* Initiate HDCP authentication if HDCP encryption enabled before it went into Standby mode */
                if(pHdmi->hdcp_requested)
                {
                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                    /* Enable the HDCP Authorization only if Core requested */
                    bAuthStart=TRUE;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Enabling HDCP Authentication, as requested by CORE");
                }
                else
                {
                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                    bAuthStart= FALSE;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabling HDCP Authentication, as requested by CORE");
                }

                usRetVal = SHIM_HDMI_Start(pHdmi,bAuthStart);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Start failed with retval=%d",usRetVal);
                }
            }
            if(usRetVal != OK)
            {
                pHdmi->video_code=hdmi_current_videocode;/*reverting back the video code and colorimetry settings to existing values if set resolution fails */
                pHdmi->vic_cea861 = hdmi_current_vic_cea861;
                pHdmi->ExtVideoCode = hdmi_current_ext_vid_code;
                pHdmi->colorimetry=hdmi_current_colorimetry;
                pHdmi->pixelFormat = hdmi_current_pixelformat;
                pHdmi->colourDepth = hdmi_current_colour_depth;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SetResolution or SHIM_HDMI_Start failed setting back the old values of video code=%d, colorimetry=%d",pHdmi->video_code,pHdmi->colorimetry.colorimetry);
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," No display attached");
            usRetVal=NOT_OK;
        }
        OSSemPost(pHdmi->pSem);

    }while(0);

   HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%u",usRetVal);
   return usRetVal;

}


/******************/
/* HDCP Functions */
/******************/

/******************************************************************************
 * Function    :  SHIM_HDMI_HdcpRestart
 * Description :  This API reinitialize the HDCP process on HDMI interface
 * Inputs      :  pHdmi       -> pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_HdcpRestart(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal = OK;
    int rv;
    OS_STATUS osStatus;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;
    HDI_PL_HDCP_STATUS_XT hdcpStateStatusPl;
    bool bReatainHDCPEncrytionFlag;
    bool bAuthStart;

    hdcpContentProtectionStatusPl.decoder=DEC_0;
    hdcpContentProtectionStatusPl.port_affected=HDMI;

    hdcpStateStatusPl.av_port=HDMI;
    hdcpStateStatusPl.decoder=DEC_0;
    do
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

        if(pHdmi->LinkIntegrityCount < (uint8_t)MAX_CHECK_LINK_INTEGRITY )
        {
            if(pHdmi->hdcp_version == HDMI_SPEC_HDCP_2_2)
            {
                pHdmi->hdcp_retry_attempts = 4;
                usRetVal = SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_AUTHENTICATE_ERROR);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                }
            }
            else
            {
                /* Restarting HDCP authentication, Need not retain HDCP encryption Flag */
                bReatainHDCPEncrytionFlag = FALSE;

                usRetVal = SHIM_HDMI_Stop(pHdmi, bReatainHDCPEncrytionFlag);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed");
                }

                OSTimeDly(25);
                usRetVal = SHIM_HDMI_SetResolution(pHdmi);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SetResolution failed");
                }

                OSTimeDly(2); /* Revisit and remove if is not needed */

                /* Start HDMI and Initiate HDCP authentication */
                /* Do not reset pHdmi->hdcp_retry_attempts */

                bAuthStart =TRUE;
                usRetVal = SHIM_HDMI_Start(pHdmi,bAuthStart);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Start failed");
                }
            }
        }
        else
        {

            pHdmi->hdcp_failed = TRUE;
            rv = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_STOP_AUTHENTICATION,NULL);
            if(rv < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_STOP_AUTHENTICATION ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_STOP_AUTHENTICATION ioctl SUCCESS");
                pHdmi->hdcp_state = HDCP_DISABLED;
                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
            }

            hdcpContentProtectionStatusPl.status = HDI_HDCP_LINK_FAILURE;
            hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting Copy protection status to core with HDI_HDCP_LINK_FAILURE");

            osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
               &hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore Failed and returned %d", osStatus);
            }
            hdcpStateStatusPl.hdcp_state=HDCP_A0_WT_4_ACTIVE_RX;
            osStatus = OSQPostToCore(HDI_EV_HDCP_STATUS_XT,
               &hdcpStateStatusPl, sizeof(HDI_PL_HDCP_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore Failed and returned %d", osStatus);
            }
        }

    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status =%u",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_EventHandlerTask
 * Description :  This API is the Task entry function and subscribe and poll for the HDMI events.
 *           It handles all the events received from HDMI device and post to the core appropriately.
 * Inputs      :  pdata    ->  pointer to the thread entry data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static void SHIM_HDMI_EventHandlerTask(void *pdata)
{
    SHIM_HDMI_t *pHdmi=NULL;
    int rv=-1;
    int events;
    struct pollfd pollfds[NUM_FDS];
    OS_STATUS osStatus = OS_NO_ERR;
    HDI_PL_HDMI_DVI_HOTPLUG_XT hdmiStatusPl;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;
    HDI_PL_HDCP_STATUS_XT    hdcpStateStatusPl;
    UBYTE os_err;
    HDMIConnectionStatus conn_status;
    HDI_STATUS usRetVal;
    int poll_timer = -1;
    unsigned int nfds;
    SHIM_POLL_MODE HdmiPollState = POLL_NORMAL;
    int hdcp_event_subscribe =  HDMI_EVENT_HOTPLUGGED | HDMI_EVENT_HOTUNPLUG;
    int HDMI_CEC_MESSAGE_MAX_LENGTH = 0;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    do
    {

        /* REVISIT -> Multiple HDMI devices have to be handled -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        /*
              * HDMI device calls "HDMI_SET_VIDEO_CODE" is failing when the box rebooted in standby mode in and leads to no HDMI output.
              * Hence set the reserve port on every reboot, if the FD is defined
              */
#ifndef SHIM_HDMI_CONFIGURE_ON_BOOTUP
        if(bInitStatus)
#endif /* SHIM_HDMI_CONFIGURE_ON_BOOTUP */
        {
            rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &conn_status);

            if(rv == -1)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"attached[%u] powered[%u]", conn_status.attached, conn_status.powered);

                if(conn_status.attached && conn_status.powered)
                {
                    pHdmi->hdcp_state = HDCP_NONE;
                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                    pHdmi->hdcpEnabled = false;
                    pHdmi->presence = true;
                    pHdmi->hdmi_state = HDMI_READY;
                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                    pHdmi->hdcp_failed = false;
                    g_SHIM_decOpCaps.capability |= HDMI_PORT_BIT;

                    usRetVal = HDIReserveHDPortXt(0, HDMI, TRUE);

                    if( OK != usRetVal )
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIReserveHDPortXt failed");
                    }
                }
            }
        }

        OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
        OSSemPost(driver_sync_sem);

        hdmiStatusPl.decoder=DEC_0;
        hdmiStatusPl.port=HDMI;
        hdcpContentProtectionStatusPl.decoder=DEC_0;
        hdcpContentProtectionStatusPl.port_affected=HDMI;
        hdcpStateStatusPl.av_port=HDMI;
        hdcpStateStatusPl.decoder=DEC_0;


#ifdef SHIM_HDMI_CEC_SUPPORT
        hdcp_event_subscribe |= HDMI_EVENT_CEC_RECEIVED;
#endif /* SHIM_HDMI_CEC_SUPPORT */
#if defined(SHIM_HDMI_HDCP_SUPPORT)
        hdcp_event_subscribe |= (HDMI_EVENT_CP_AUTHENTICATED | HDMI_EVENT_CP_AUTHENTICATION_FAILED
              | HDMI_EVENT_CP_KSV_REVOKED   | HDMI_EVENT_CP_KSV_INVALID
              | HDMI_EVENT_CP_LINK_INTEGRITY_FAILED
              | HDMI_EVENT_CP_LINK_INTEGRITY_NO_ACK);
        if (pHdmi->hdcp_version == HDISHIM_HDCP_VER_2_2 )//if (pHdmi->hdcp_version == HDMI_SPEC_HDCP_2_2 )
        {
            hdcp_event_subscribe |= (HDMI_EVENT_CP_REPEATER
              | HDMI_EVENT_CP_REAUTH_REQ
              | HDMI_EVENT_CP_MAX_DEVS_EXCEEDED
              | HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED
              | HDMI_EVENT_CP_HDCP2_LEGACY_DEVICE_DOWNSTREAM
              | HDMI_EVENT_CP_HDCP1_DEVICE_DOWNSTREAM);
        }
#endif /* SHIM_HDMI_HDCP_SUPPORT */


        rv = HDMI_IOCTL(pHdmi->fd, HDMI_SUBSCRIBE_EVENTS, hdcp_event_subscribe);

        if(rv < 0) /* HDMI_SUBSCRIBE_EVENTS Failed */
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SUBSCRIBE_EVENTS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
        }
        else
        {
            while(true)
            {
                if(POLL_NORMAL == HdmiPollState)
                {
                    pollfds[HDMI_IDX].fd = pHdmi->fd;
                    pollfds[HDMI_IDX].events = POLLPRI;
                    pollfds[HDMI_IDX].revents = 0;
                    pollfds[HDMI_FIFO_IDX].fd    = f_HdmiFifoReadFd;
                    pollfds[HDMI_FIFO_IDX].events    = POLLIN |POLLNVAL;
                    pollfds[HDMI_FIFO_IDX].revents    = 0;
                    poll_timer = 1000; /* one second */
                    nfds = NUM_FDS;
                }
                else if(POLL_SUSPEND == HdmiPollState)
                {
                    pollfds[0].fd    = f_HdmiFifoReadFd;
                    pollfds[0].events    = POLLIN |POLLNVAL;
                    pollfds[0].revents    = 0;
                    poll_timer = -1; /* infinity */
                    nfds =1;
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
                    OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"<Suspend> SHIM_HDMI_EventHandlerTask");
                }
                rv = poll(pollfds, nfds, poll_timer); /* poll for events */

                if(rv > 0)
                {

                    if((pollfds[nfds-1].revents & POLLIN) != 0)
                    {
                        char acHDMI_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = {0};
                        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
                        if(os_err!=OS_NO_ERR)
                        {
                           HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
                           continue;
                        }
                        usRetVal = SHIM_HDMI_ReadFifo( acHDMI_Fifo_buf );
                        if(usRetVal != OK)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReadFifo failed %d", usRetVal);
                        }
                        if( (strstr( acHDMI_Fifo_buf,     SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST) != NULL) &&
                            (HdmiPollState != POLL_SUSPEND))
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST [%s]", acHDMI_Fifo_buf );

                            rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &conn_status);

                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"attached[%u] powered[%u]", conn_status.attached, conn_status.powered);

                            if(conn_status.attached && conn_status.powered)
                            {
                                SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(pHdmi);

                                OSTimeDly(g_Hdmi_Hdcp_Start_Delay);

                                usRetVal =  SHIM_SelectPreferedHDCPProtocol();

                                if(usRetVal != OK)
                                {
                                    hdcpContentProtectionStatusPl.status = HDI_HDCP_RX_NO_HDCP_SUPPORT;

                                    osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,&hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                                    if(osStatus != OS_NO_ERR)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                    }

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_SelectPreferedHDCPProtocol failed %d", usRetVal);
                                }
                            }
                            else
                            {
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"attached[%u] powered[%u], hence not starting HDCP", conn_status.attached, conn_status.powered);
                            }
                        }
                        else if( strstr( acHDMI_Fifo_buf,     SHIM_POLL_SUSPEND) != NULL )
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI POLL SUSPEND [%s]", acHDMI_Fifo_buf);
                            HdmiPollState    = POLL_SUSPEND;
                        }
                        else if(strstr( acHDMI_Fifo_buf,     SHIM_POLL_RE_START) != NULL )
                        {
                             HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI POLL RE_START [%s]", acHDMI_Fifo_buf);
                             HdmiPollState    = POLL_NORMAL;
#ifdef ENABLE_DRIVER_SYNC
                            OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
                            OSSemPost(driver_sync_sem);
#endif /* #ifdef ENABLE_DRIVER_SYNC */
                        }
                        OSSemPost(pHdmi->pSem);
                        continue;
                    }

                    if((pollfds[HDMI_IDX].revents & POLLPRI) != 0)
                    {
                        rv = HDMI_IOCTL(pHdmi->fd, HDMI_GET_EVENTS, &events);

                        if(rv == -1)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_EVENTS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                        }
                        else
                        {
                            OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
                            if(os_err!=OS_NO_ERR)
                            {
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
                                continue;
                            }
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_EVENTS ioctl SUCCESS and Events received:%x",events);
                            if(events & HDMI_EVENT_HOTPLUGGED)
                            {
                                rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
                                if(rv == -1)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);

                                }
                                else if((pHdmi->status.powered && pHdmi->status.attached))// && !pHdmi->presence)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTPLUGGED");

                                    SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HOTPLUG);

                                    /*
                                      Handle the case when we get two hotplug events one after the other
                                      We need to reinitialize the HDMI Device
                                   */
                                    if(HDMI_AV_RUNNING == pHdmi->hdmi_state)
                                    {
                                        /* Recieved HOT Plug event,HDMI device is going to be restart now,
                                        *  Need not retain HDCP encryption Flag
                                        */
                                        bool bReatainHDCPEncrytionFlag = FALSE;
                                        usRetVal =SHIM_HDMI_Stop(pHdmi, bReatainHDCPEncrytionFlag);
                                        if(usRetVal != OK)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed");
                                        }
                                    }
                                    pHdmi->hdmi_post_hotplug = false; /* making it false here as proper hotplug has come from driver. */
                                    pHdmi->running = false;
                                    pHdmi->presence = true;
                                    pHdmi->hdmi_state = HDMI_READY;
                                    pHdmi->bRxHDCPSupport = false;
                                    pHdmi->LinkIntegrityCount = 0;

                                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                                    pHdmi->hdcp_failed = FALSE;
                                    pHdmi->hdcp2version_reg = 0;
                                    pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;
                                    pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;

                                    OSTimeDly(SHIM_HDMI_SETTLING_TIME);  /* Settling time */

                                    hdmiStatusPl.hotplug = TRUE;
                                    if(isgenie==FALSE)
                                    {
                                        osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                             &hdmiStatusPl, sizeof(hdmiStatusPl));
                                    }
                                    if(osStatus != OS_NO_ERR)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                    }

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT

                                    if(SHIMPanoramaUpdateParam(PAN_PARAM_S_HDMI_STATUS,SHIM_HDMI_DEVICE_0,(void *) (&pHdmi->presence))==OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                                    }
                                    else
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                                    }
#endif
                                }
                                else
                                {
                                   pHdmi->presence = false;
                                }

                                pHdmi->hdcp_state = HDCP_NONE;
                                pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                pHdmi->hdcpEnabled = false;
                                SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                                SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                            }

#ifdef SHIM_HDMI_CEC_SUPPORT
                            if((events & HDMI_EVENT_CEC_RECEIVED) &&
                               (g_hdmicec.cecEnable == TRUE) &&
                               /* Skip CEC event handling when user_cec_enable is FALSE. */
                               (g_hdmicec.user_cec_enable == TRUE))
                            {

                                bool cec_supported = false;
                                HDMICECRead cec_msgs_read;
                                HDMICECMessage msg;
                                uint8_t i;
                                uint8_t opcode;
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
                                if(f_is_cec_logical_address_set == FALSE)
                                {
                                    SHIM_HDMICecSetLogicalAddrAndReportPhyAddr();
                                    f_is_cec_logical_address_set = TRUE;
                                }
#endif
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," CEC => Got HDMI_EVENT_CEC_RECEIVED event ");
                                cec_msgs_read.messages = &msg;
                                cec_msgs_read.numMessages = 1U;

                                if ((pHdmi->caps.version == HDMI_CAP_V0)||(pHdmi->caps.version == HDMI_CAP_V1))
                                {
                                    cec_supported = ((pHdmi->features & HDMI_FEATURE_CEC) != 0x00000000U);
                                }
                                else if(pHdmi->caps.version ==HDMI_CAP_V2)
                                {
                                    cec_supported = ((pHdmi->features & HDMI_FEATURE_EXTENDED_CEC) != 0x00000000U);
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_VERSION UNKNOWN ");
                                }
                                if (cec_supported)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," CEC Supported ");
#ifdef HDMI_FEATURE_CEC
                                    if((pHdmi->features & HDMI_FEATURE_CEC)!=0)
                                    {
                                        rv = ioctl(pHdmi->fd, HDMI_CEC_READ, &cec_msgs_read);
                                    }
#endif  /*HDMI_FEATURE_CEC*/
#ifdef HDMI_FEATURE_EXTENDED_CEC
                                    if((pHdmi->features & HDMI_FEATURE_EXTENDED_CEC)!=0)
                                    {
                                        rv = ioctl(pHdmi->fd, HDMI_CEC_READ_EX, &cec_msgs_read);
                                    }
#endif  /*HDMI_FEATURE_EXTENDED_CEC*/


                                    if (rv < 0)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDMI_CEC_READ failed ");
                                    }
                                    else
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_READ success ");

                                        for (i = 0U ; i < cec_msgs_read.numMessagesReturned ; i++)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Handling message %d/%d ", (i+1U), cec_msgs_read.numMessagesReturned);

                                            opcode = cec_msgs_read.messages[i].message[0];

                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," opcode = 0x%x ",opcode);

                                            if(opcode == HDMI_CEC_OPCODE_OSD_NAME)
                                            {

                                                HDMICECMessage hdmi_cec_message;
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Got GIVE OSD Name event ");

                                                /* first 4 bits: initiator */
                                                hdmi_cec_message.header = (uint8_t)(pHdmi->cec_logical_address << 4);
                                                /* last 4 bits: destination */
                                                hdmi_cec_message.header += 0u;

                                                hdmi_cec_message.messageLength = 0U;
                                                memset(hdmi_cec_message.message, '\0', sizeof(hdmi_cec_message.message));
                                                HDMI_CEC_MESSAGE_MAX_LENGTH = sizeof(hdmi_cec_message.message);

                                                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = HDMI_CEC_OPCODE_SET_OSD_NAME;

                                                /* The default OSD name will be "STB" and ifdef SHIM_CONFIG_HDMI_CEC_OSD_NAME the OSD name will be project specific */
#ifdef SHIM_CONFIG_HDMI_CEC_OSD_NAME
                                                if(sizeof(SHIM_CONFIG_HDMI_CEC_OSD_NAME) < HDMI_CEC_MESSAGE_MAX_LENGTH-1)
                                                {
                                                    hdmi_cec_message.messageLength+=sizeof(SHIM_CONFIG_HDMI_CEC_OSD_NAME);
                                                }
                                                else
                                                {
                                                     hdmi_cec_message.messageLength+=HDMI_CEC_MESSAGE_MAX_LENGTH-1;
                                                }
                                                strncat(hdmi_cec_message.message,SHIM_CONFIG_HDMI_CEC_OSD_NAME,HDMI_CEC_MESSAGE_MAX_LENGTH-1);
#else
                                                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = 0x53U;
                                                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = 0x54U;
                                                hdmi_cec_message.message[hdmi_cec_message.messageLength++] = 0x42U;

#endif /*SHIM_CONFIG_HDMI_CEC_OSD_NAME */
                                                hdmi_cec_message.messageLength *= 8;

                                                rv = cecWriteIoctl(&hdmi_cec_message);
                                                if (rv < 0)
                                                {
                                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Error in HDMI_CEC_WRITE , errno = %d, (%s)", errno, strerror(errno));
                                                }
                                                else
                                                {
                                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI_CEC_WRITE success ");
                                                }
                                            }
                                            else if(opcode == HDMI_CEC_OPCODE_STANDBY)
                                            {
                                                if(f_operatingMode==NORMAL_MODE)
                                                {
                                                    SHIM_hdmiCEC_reportStandbyKeytoCore();
                                                }
                                            }
                                            else if(opcode ==HDMI_CEC_OPCODE_GIVE_POWER_STATUS)
                                            {
                                                SHIM_hdmiCEC_give_power_status(pHdmi);
                                            }
                                            else if(opcode == HDMI_CEC_OPCODE_GIVE_PHYSICAL_ADDRESS)
                                            {
                                                SHIM_hdmiCEC_give_physical_address(pHdmi);
                                            }
                                            else if(opcode==HDMI_CEC_OPCODE_SET_STREAM_PATH)
                                            {
                                                if(pHdmi->cec_src_physical_addr[0]==cec_msgs_read.messages[i].message[1]  &&  pHdmi->cec_src_physical_addr[1]==cec_msgs_read.messages[i].message[2])
                                                {
                                                    SHIM_hdmiCEC_set_stream_path(pHdmi);
                                             
                                                    if(f_operatingMode == STANDBY_MODE)
                                                    {
                                                       SHIM_hdmiCEC_reportStandbyKeytoCore();
                                                    }
                                                }
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
                                                else
                                                {
                                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                                             "CEC => SET_STREAM_PATH: does not match STB address");
                                                    SHIM_hdmiCEC_UpdateTvActiveSourceStatus(
                                                        pHdmi,
                                                        HDMI_CEC_OPCODE_SET_STREAM_PATH,
                                                        &cec_msgs_read.messages[i]);
                                                }
#endif
                                            }
#ifdef SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE
                                            else if (opcode == HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE)
                                            {
                                                SHIM_hdmiCEC_request_active_source(pHdmi);
                                            }
#endif /* SHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE */
#ifdef SHIM_HDMI_CEC_HANDLE_KEY_EVENT_SUPPORT
                                            else if (opcode == HDMI_CEC_OPCODE_MENU_REQUEST)
                                            {
                                                SHIM_hdmiCEC_menu_request(cec_msgs_read,i,pHdmi);
                                            }
                                            else if(opcode == HDMI_CEC_OPCODE_USER_CONTROL_PRESSED )
                                            {
                                                g_hdmicec.keyEvent = TRUE;
                                                SHIM_hdmiCEC_handle_key_event(cec_msgs_read,i);
                                            }
#endif /*SHIM_HDMI_CEC_HANDLE_KEY_EVENT_SUPPORT*/
                                            else if (opcode == HDMI_CEC_OPCODE_ROUTING_CHANGE)
                                            {
#ifdef SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
                                                SHIM_hdmiCEC_UpdateTvActiveSourceStatus(
                                                    pHdmi, opcode,
                                                    &cec_msgs_read.messages[i]);
#else
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                                         "opcode 0x%x ignored", opcode);
#endif /* SHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE */
                                            }
                                            else
                                            {
                                                SHIM_hdmiCEC_abort_opcode(pHdmi,opcode);
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"opcode 0x%x IGNORED",opcode );
                                            }
                                        }
                                    }
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR," CEC Not Supported ");
                                }
                            }
#endif /* SHIM_HDMI_CEC_SUPPORT */
                            if(events & HDMI_EVENT_HOTUNPLUG)
                            {
                                rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
                                if(rv == -1)
                                {
                                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                                }
                                else if(!(pHdmi->status.attached && pHdmi->status.powered))
                                {
                                    SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HOTUNPLUG);
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTUNPLUGGED");
                                    hdmiStatusPl.hotplug = FALSE;
                                    hdmiStatusPl.decoder = DEC_0;
                                    hdmiStatusPl.port = HDMI;

                                    if(pHdmi->presence)
                                    {
                                        if(isgenie==FALSE)
                                        {
                                            osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                                &hdmiStatusPl, sizeof(hdmiStatusPl));
                                        }
                                        if(osStatus != OS_NO_ERR)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                        }
                                    }

                                    pHdmi->running = false;
                                    pHdmi->hdmi_state = HDMI_ATTACHED;
                                    pHdmi->hdcp_state = HDCP_NONE;
                                    pHdmi->hdcpEnabled = false;
                                    pHdmi->presence = false;
                                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                    pHdmi->bRxHDCPSupport = false;
                                    pHdmi->hdcp2version_reg = 0;
                                    pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;
                                    pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;
                                    pHdmi->bSCDC_present = false;

 #ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                                if(SHIMPanoramaUpdateParam(PAN_PARAM_S_HDMI_STATUS,SHIM_HDMI_DEVICE_0,(void *) (&pHdmi->presence))==OK)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                                }
 #endif
                                    SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                                    SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                                }
                            }
#if defined(SHIM_HDMI_HDCP_SUPPORT)
                            if(events & HDMI_EVENT_CP_AUTHENTICATED )
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_AUTHENTICATED);

                                if(pHdmi->running == true)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_AUTHENTICATED and started ENCRYPTION");
                                    pHdmi->hdcpEnabled = true;
                                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_ENABLED;
                                    pHdmi->hdcp_state = HDCP_AUTHENTICATED;
                                    pHdmi->bRxHDCPSupport = true;
                                    pHdmi->LinkIntegrityCount = 0;

                                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                                    pHdmi->hdcp_failed = false;

                                    if (pHdmi->curr_hdcp_order_version != pHdmi->hdcp_order_version)
                                    {
                                        SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(pHdmi);

                                        if(SHIM_SelectPreferedHDCPProtocol() != OK)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_SelectPreferedHDCPProtocol failed ");
                                        }
                                    }
                                    else
                                    {

                                        hdcpContentProtectionStatusPl.status = HDI_HDCP_OK;
                                            hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;

                                        SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSQPostToCore - HDI_HDCP_OK - HDI_EV_COPY_PROTECTION_STATUS_XT");
                                        osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                                                 &hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                                        if(osStatus != OS_NO_ERR)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                        }

                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSQPostToCore - HDCP_A4_AUTHENTICATED - HDI_EV_HDCP_STATUS_XT");
                                        hdcpStateStatusPl.hdcp_state=HDCP_A4_AUTHENTICATED;
                                        osStatus = OSQPostToCore(HDI_EV_HDCP_STATUS_XT,
                                                &hdcpStateStatusPl, sizeof(HDI_PL_HDCP_STATUS_XT));
                                        if(osStatus != OS_NO_ERR)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                        }
                                    }
                                }
                            }

                            if(events & HDMI_EVENT_CP_AUTHENTICATION_FAILED )
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_AUTHENTICATION_FAILED);
                                if(pHdmi->running == true)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_AUTHENTICATION_FAILED");

                                    usRetVal = SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_AUTHENTICATE_ERROR);
                                    if(usRetVal != OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                                    }
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }

                            }

                            if(events & HDMI_EVENT_CP_KSV_REVOKED)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_KSV_REVOKED);
                                if(pHdmi->running == true)
                                {

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_KSV_REVOKED");

                                    usRetVal = SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_RX_BKSV_REVOKED);
                                    if(usRetVal != OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                                    }
                                }
                                else
                                {
                                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }
                            }

                            if(events & HDMI_EVENT_CP_KSV_INVALID)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_KSV_INVALID);

                                if(pHdmi->running == true)
                                {

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_KSV_INVALID");

                                    usRetVal =SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_RX_BKSV_ERROR);
                                    if(usRetVal != OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                                    }
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }
                            }

                            if((events & HDMI_EVENT_CP_LINK_INTEGRITY_FAILED)
                                || (events & HDMI_EVENT_CP_LINK_INTEGRITY_NO_ACK)
                                || (events & HDMI_EVENT_CP_REAUTH_REQ)
                            )
                            {
                                if(events & HDMI_EVENT_CP_LINK_INTEGRITY_FAILED)
                                {
                                   SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_LINK_INTEGRITY_FAILED);
#ifdef ENABLE_TEVEL_SENSOR
                                   CoreSendHDCPStatus(HDI_HDCP_LINK_FAILURE);
#endif
                                }
                                else if (events & HDMI_EVENT_CP_LINK_INTEGRITY_NO_ACK)
                                {
                                   SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HDCP_LINK_INTEGRITY_NOACK);
#ifdef ENABLE_TEVEL_SENSOR
                                   CoreSendHDCPStatus(HDI_HDCP_NO_AUTHENTICATED_LINK);
#endif
                                }
                                else
                                {
                                    SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_EVENT_CP_REAUTH_REQ);
                                }
                                if(pHdmi->running == true)
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_LINK_INTEGRITY_FAILED or HDMI_EVENT_CP_REAUTH_REQ, event:%#x",events);

                                    rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
                                    if(rv == -1)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                                    }

                                    if(!(pHdmi->status.attached && pHdmi->status.powered))
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTUNPLUGGED");
                                        hdmiStatusPl.hotplug = FALSE;
                                        hdmiStatusPl.decoder = DEC_0;
                                        hdmiStatusPl.port = HDMI;
                                        pHdmi->hdcp2version_reg = 0;

                                        if(pHdmi->presence)
                                        {

                                        if(isgenie==FALSE)
                                        {
                                            osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                               &hdmiStatusPl, sizeof(hdmiStatusPl));
                                        }
                                            if(osStatus != OS_NO_ERR)
                                            {
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                            }
                                        }

                                        pHdmi->running = false;
                                        pHdmi->hdmi_state = HDMI_ATTACHED;
                                        pHdmi->hdcp_state = HDCP_NONE;
                                        pHdmi->hdcpEnabled = false;
                                        pHdmi->presence = false;
                                        pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                        pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;

 #ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                                         if(SHIMPanoramaUpdateParam(PAN_PARAM_S_HDMI_STATUS,SHIM_HDMI_DEVICE_0,(void *) (&pHdmi->presence))==OK)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                                        }
                                        else
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                                        }
 #endif

                                        SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                                        SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                                    }
                                    else
                                    {
                                        pHdmi->LinkIntegrityCount++;
                                        pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                        pHdmi->running = true;
                                        SHIM_HDMI_HdcpRestart(pHdmi);
                                    }

                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }
                            }
                            else if (HDMI_EVENT_CP_REPEATER & events)
                            {
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_REPEATER");
                            }
                            else if (HDMI_EVENT_CP_MAX_DEVS_EXCEEDED & events)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_EVENT_CP_MAX_DEVS_EXCEEDED);

                                if(pHdmi->running == true)
                                {

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_MAX_DEVS_EXCEEDED");

                                    usRetVal = SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_RX_DEVICES_EXCEEDED);
                                    if(usRetVal != OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                                    }
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }

                            }
                            else if (HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED & events)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED);

                                if(pHdmi->running == true)
                                {

                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_CP_MAX_CASCADE_EXCEEDED");

                                    usRetVal = SHIM_HDMIHDCPRestartAuthentication(pHdmi,HDI_HDCP_REPEATER_DEPTH_EXCEEDED);
                                    if(usRetVal != OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMIHDCPRestartAuthentication failed %d", usRetVal);
                                    }
                                }
                                else
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI device is not in running state and received events :%x",events);
                                }
                            }
                            else if (HDMI_EVENT_CP_HDCP2_LEGACY_DEVICE_DOWNSTREAM & events)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_EVENT_CP_HDCP2_LEGACY_DEVICE_DOWNSTREAM);

                            }
                            else if (HDMI_EVENT_CP_HDCP1_DEVICE_DOWNSTREAM & events)
                            {
                                SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_EVENT_CP_HDCP1_DEVICE_DOWNSTREAM);
                            }

#endif /* SHIM_HDMI_HDCP_SUPPORT */
                            OSSemPost(pHdmi->pSem);
                        }
                    }

                }
                else  /* Poll returned 0 */
                {
                    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
                    if(os_err!=OS_NO_ERR)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
                        continue;
                    }
#ifdef SHIM_HDMI_STANDBY_SUPPORTED
                    if(!pHdmi->hdmi_standby || pHdmi->running)
#endif
                    {
                        if((pHdmi->hdmi_state != HDMI_CLOSED) || (pHdmi->hdmi_state != HDMI_OPENED))
                        {
                            rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &conn_status);
                            if(rv == -1)
                            {
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                            }
                            else
                            {
                                // HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_CONNECTION_STATUS Success");
                                if((!(conn_status.attached && conn_status.powered) && pHdmi->presence) ||
                                    (pHdmi->hdmi_standby  && pHdmi->running))
                                {
                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTUNPLUGGED");
                                    hdmiStatusPl.hotplug = FALSE;
                                    hdmiStatusPl.decoder = DEC_0;
                                    hdmiStatusPl.port = HDMI;

                                    if(pHdmi->presence)
                                    {
                                        if(isgenie==FALSE)
                                        {
                                            osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                                 &hdmiStatusPl, sizeof(hdmiStatusPl));
                                        }
                                        if(osStatus != OS_NO_ERR)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                        }
                                    }

                                    pHdmi->running = false;
                                    pHdmi->hdmi_state = HDMI_ATTACHED;
                                    pHdmi->hdcpEnabled = false;
                                    pHdmi->hdcp_state = HDCP_NONE;
                                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                    pHdmi->presence = false;
                                    pHdmi->hdcp2version_reg = 0;
                                    pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;
                                    pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                                    if(SHIMPanoramaUpdateParam(PAN_PARAM_S_HDMI_STATUS,SHIM_HDMI_DEVICE_0,(void *) (&pHdmi->presence))==OK)
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                                    }
                                    else
                                    {
                                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                                    }
 #endif

                                    SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                                    SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                                }
                                else  /* Consider Standby Scenario*/
                                {
                                    if(isgenie==FALSE) // !isgenie
                                    {
                                        if((!pHdmi->presence || pHdmi->hdmi_post_hotplug == true ) && conn_status.attached && conn_status.powered)
                                        {
                                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got HDMI_EVENT_HOTPLUGGED");
                                            SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, HDMI_HOTPLUG);

                                           /*
                                              Handle the case when we get two hotplug events one after the other
                                              We need to reinitialize the HDMI Device
                                              */
                                            if(HDMI_AV_RUNNING == pHdmi->hdmi_state)
                                            {
                                                rv = HDMI_IOCTL (pHdmi->fd, HDMI_STOP,NULL);
                                                if(rv == -1)
                                                {
                                                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_STOP ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                                                    usRetVal = NOT_OK;
                                                }

                                                pHdmi->running = false;
                                            }
                                            pHdmi->hdmi_post_hotplug = false; /* after sending once after restart poll make it false, as posting should not keep happening */
                                            pHdmi->hdcp_state = HDCP_NONE;
                                            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                                            pHdmi->hdcpEnabled = false;

                                            pHdmi->presence = true;
                                            pHdmi->hdmi_state = HDMI_READY;

                                            pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                                            pHdmi->hdcp_failed = false;

                                            pHdmi->hdcp2version_reg = 0;
                                            pHdmi->curr_hdcp_protocol  = HDISHIM_HDCP_NOT_SUPPORTED;
                                            pHdmi->hdcp_version_tv = HDISHIM_HDCP_NOT_SUPPORTED;


                                            OSTimeDly(SHIM_HDMI_SETTLING_TIME);  /* Settling time */

                                            SHIM_HDMI_STATE_TIME_STAMP(pHdmi, pHdmi->hdmi_state);
                                            SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);

                                            hdmiStatusPl.hotplug = TRUE;
                                            osStatus = OSQPostToCore(HDI_EV_HDMI_DVI_HOTPLUG_XT,
                                            &hdmiStatusPl, sizeof(hdmiStatusPl));

                                            if(osStatus != OS_NO_ERR)
                                            {
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                                            } /* if(!pHdmi->presence && conn_status.attached && .... */
    #ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                                             if(SHIMPanoramaUpdateParam(PAN_PARAM_S_HDMI_STATUS,SHIM_HDMI_DEVICE_0,(void *) (&pHdmi->presence))==OK)
                                            {
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMPanoramaUpdateParam was successful");
                                            }
                                            else
                                            {
                                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMPanoramaUpdateParam failed ERRNO is %d",errno);
                                            }
     #endif
                                        }

                                    }
                                } /* if((!(conn_status.attached && conn_status.powered)  ... */
                            }/* if(rv == -1) */
                        } /* if((pHdmi->hdmi_state != HDMI_CLOSED) || (pHdmi->hdmi_state != H ... */
                    } /* if(!pHdmi->hdmi_standby || pHdmi->running) */


                    if (pHdmi->running  && pHdmi->hdcp_version >= HDMI_SPEC_HDCP_2_2  && pHdmi->hdcp_version_tv  != HDISHIM_HDCP_VER_2_2)
                    {
                        SHIM_HDMI_ReqHDCP2Version(pHdmi);
                    }
                    OSSemPost(pHdmi->pSem);
                }
            }  /* while Loop */
        } /* if(rv < 0) -- HDMI_SUBSCRIBE_EVENTS Failed */
    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}




static HDI_STATUS SHIM_HDMIHDCPRestartAuthentication(SHIM_HDMI_t *pHdmi, HDI_HDCP_STATUS HDCPStatus )
{

    int rv = 0;
    int i = 0;

    HDI_STATUS retval = OK;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;
    OS_STATUS osStatus;
    HDI_PL_HDCP_STATUS_XT hdcpStateStatusPl;

    hdcpContentProtectionStatusPl.decoder=DEC_0;
    hdcpContentProtectionStatusPl.port_affected=HDMI;

    hdcpStateStatusPl.av_port=HDMI;
    hdcpStateStatusPl.decoder=DEC_0;

    rv = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_STOP_AUTHENTICATION,NULL);
    if(rv < 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_STOP_AUTHENTICATION ioctl failed, rrno = %d,error message:%s",errno,strerror(errno));
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_STOP_AUTHENTICATION ioctl SUCCESS");
        pHdmi->hdcp_state = HDCP_DISABLED;
    }


    pHdmi->hdcp_retry_attempts--;

    if (pHdmi->hdcp_retry_attempts <= 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"applying HDCP protocol %u failed", pHdmi->curr_hdcp_protocol);
        for(i=0; i<HDISHIM_HDCP_MAX_VERSIONS;i++)
        {
            if ((pHdmi->curr_hdcp_protocol == pHdmi->hdcp_protocol_list_mw[i]))
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Current HDCP protocol %u found @ %u", pHdmi->curr_hdcp_protocol, i);
                break;
            }
        }

        for (i=i+1;i<HDISHIM_HDCP_MAX_VERSIONS;i++)
        {
            if (HDISHIM_HDCP_NOT_SUPPORTED != pHdmi->hdcp_protocol_list_mw[i])
            {
                pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                pHdmi->hdcp_state = HDCP_NONE;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Trying HDCP protocol %u @ %u", pHdmi->hdcp_protocol_list_mw[i], i);
                retval = SHIM_IsHDCPProtocolSupportedByTV (pHdmi->hdcp_protocol_list_mw[i]);
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Protocol %s, Supported by TV : %s",(pHdmi->hdcp_protocol_list_mw[i] ==HDISHIM_HDCP_VER_2_2) ? "2.2" : (pHdmi->hdcp_protocol_list_mw[i] ==HDISHIM_HDCP_VER_1_X) ? "1.x":"Invalid",(retval == 0)? "YES":"NO");
                if (retval == OK)
                {
                    retval = SHIM_SwitchHDCPProtocol(pHdmi->hdcp_protocol_list_mw[i]);
                    break;
                }
            }
        }

        if (i >= HDISHIM_HDCP_MAX_VERSIONS)
        {
            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
            pHdmi->bRxHDCPSupport = false;
            pHdmi->running = true;
            pHdmi->hdcp_failed = true;
            pHdmi->hdcp_retry_attempts = 0;

            hdcpContentProtectionStatusPl.status = HDCPStatus;
            hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;

            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"posting hdcpContentProtectionStatus to CORE with status=%d, protocol : %d",hdcpContentProtectionStatusPl.status,hdcpContentProtectionStatusPl.hdcp_protocol);
            osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                        &hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                retval = NOT_OK;
            }

            if(HDCPStatus== HDI_HDCP_RX_BKSV_REVOKED)
            {
                hdcpStateStatusPl.hdcp_state=HDCP_A1_EXCHANGE_KSV;
            }
            else
            {
                hdcpStateStatusPl.hdcp_state=HDCP_A0_WT_4_ACTIVE_RX;
            }
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting hdcpStateStatus to CORE with hdcp state=%d", hdcpStateStatusPl.hdcp_state);
            osStatus = OSQPostToCore(HDI_EV_HDCP_STATUS_XT,
                        &hdcpStateStatusPl, sizeof(HDI_PL_HDCP_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                retval = NOT_OK;
            }
        }
    }
    else
    {
        if (pHdmi->curr_hdcp_order_version != pHdmi->hdcp_order_version)
        {
            SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(pHdmi);

            retval =  SHIM_SelectPreferedHDCPProtocol ();

            if(retval != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_SelectPreferedHDCPProtocol failed %d", retval);
            }
        }
        else
        {
            retval =  SHIM_HDMI_HDCP_Start(pHdmi);
            if(retval != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_HDCP_Start failed %d", retval);
            }
        }
    }
    return retval;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_GetResolution
 * Description :  This API extracts the information of the specified EEDID block
 * Inputs      :  pBlender_Height   -> pointer to hold HDMI Vertical Resolution
 *                pBlender_Width    -> pointer to hold HDMI HOrizontal Resolution
 * Ouputs      :  pBlender_Height   -> holds HDMI Vertical Resolution
 *                pBlender_Width    -> holds HDMI HOrizontal Resolution
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

void SHIM_HDMI_GetResolution(USHORT *pBlender_Height,USHORT *pBlender_Width)
{
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    *pBlender_Height = pHdmi->resolution.vertical;
    *pBlender_Width  = pHdmi->resolution.horizontal;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_Exit
 * Description :  This API is the HDMI exit function to clean the resource and close the HDMI device
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  None
 ******************************************************************************/

void SHIM_HDMI_Exit(void)
{
    SHIM_HDMI_t *pHdmi=NULL;
    uint8_t uiDevCnt;
    HDI_STATUS usRetVal = OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for(uiDevCnt=0;uiDevCnt < SHIM_HDMI_MAX_DEVICES;uiDevCnt++)
    {
        pHdmi = &g_Hdmi[uiDevCnt];
        if(pHdmi->fd!=-1)
        {
            /*there is no api to delete the task*/
#ifdef SHIM_CONFIG_HDMI_OUTLET_SUPPORT
            /* Close HDMI Outlet device */
            usRetVal = SHIM_DIGITAL_OUTLET_Close( &pHdmi->f_hdmiFd);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_Close returned %u", usRetVal);
            }
#endif /* SHIM_CONFIG_HDMI_OUTLET_SUPPORT */
            SHIM_HDMI_CLOSE(pHdmi->fd);
            pHdmi->fd=-1;
        }
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}


/******************************************************************************
 * Function:      SHIM_HDMI_proc_read_handler
 * Inputs:         buffer into which the HDMI details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for HDMI device.
 *                    This would be invoked when the user is interested in the state of the HDMI device.
 ******************************************************************************/
void SHIM_HDMI_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;

#ifdef SHIM_HDMI_DEVICE_DEBUG
    SHIM_HDMI_Debug();
#endif /* SHIM_HDMI_DEVICE_DEBUG*/

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
            buf_len += sprintf(buf+buf_len,"\t If arguments are not passed, this will return all the details regarding the HDMI device\n");
            buf_len += sprintf(buf+buf_len,"\t Following arguments are valid. [help/hdmi_state/hdcp_state/protocol].\n");
            buf_len += sprintf(buf+buf_len,"\t [state] - Displays the state of the video decoder \n ");
            buf_len += sprintf(buf+buf_len,"\t [capabilities] - Displays the capabilities along with the xconnection, configured params and video parameters \n ");

        }
        else if (!strcmp(arglist,"hdmi_state"))
        {
            for (i=0;i<SHIM_HDMI_MAX_DEVICES;i++)
            {
                buf_len += sprintf(buf+buf_len,"HDMI Device: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t HDMI State: %d \r\n",g_Hdmi[i].hdmi_state);
            }
        }
        else if (!strcmp(arglist,"hdcp_state"))
        {
            for (i=0;i<SHIM_HDMI_MAX_DEVICES;i++)
            {
                buf_len += sprintf(buf+buf_len,"HDMI Device: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t HDMI HDCP State: %d \r\n",g_Hdmi[i].hdcp_state);
            }
        }
        else if (!strcmp(arglist,"protocol"))
        {
            for (i=0;i<SHIM_HDMI_MAX_DEVICES;i++)
            {
                buf_len += sprintf(buf+buf_len,"HDMI Device: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t HDMI protocol(DVI=1,HDMI=2)    :%d",g_Hdmi[i].protocol);
            }
        }
        else
        {
           buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
           buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/state/capabililties/videoblankedstatus]. \n");
        }
    }
    else
    {
        for (i=0;i<SHIM_HDMI_MAX_DEVICES;i++)
        {
            buf_len += sprintf(buf+buf_len,"HDMI Device: %d \r\n",i);
            buf_len += sprintf(buf+buf_len,"\t HDMI State: %d \r\n",g_Hdmi[i].hdmi_state);
            buf_len += sprintf(buf+buf_len,"\t HDMI HDCP State: %d \r\n",g_Hdmi[i].hdcp_state);
            buf_len += sprintf(buf+buf_len,"\t HDMI StandbyMode : %s \r\n", (g_Hdmi[i].hdmi_standby)?"TRUE" : "FALSE");
            buf_len += sprintf(buf+buf_len,"\t HDMI Device video code     :%d",g_Hdmi[i].video_code);
            buf_len += sprintf(buf+buf_len,"\t HDMI Device Calorimetry    :%d",g_Hdmi[i].colorimetry.colorimetry);
            buf_len += sprintf(buf+buf_len,"\t HDMI Device Pixel Format   :%d",g_Hdmi[i].pixelFormat);
            buf_len += sprintf(buf+buf_len,"\t HDMI protocol(DVI=1,HDMI=2)    :%d",g_Hdmi[i].protocol);
            /* Revisit for Capabilities, Configuration and other */
            /* Also condifer EEDID, BCAPS and BSTATUS register information */
        }
    }
    return;
}




/******************************************************************************
 * Function    :  SHIM_HDMI_3D_VIC_Config
 * Description :  This API calculates the 3D VIC data
 * Inputs      :  hdmi_3d_ext_data       -> HDI_HDMI_3D_EXT_DATA structure
 * Ouputs      :  vsi_3D_VIC_payload -> contains corresponding CDI VIC data
 * Returns     :  OK on Success
 *      HARDWARE_RESTRICTION on Failure
 ******************************************************************************/
HDI_STATUS SHIM_HDMI_3D_VIC_Configure (HDI_HDMI_VIC hdmi_vic,uint8_t *vsi_3D_VIC_payload)
{
    HDI_STATUS status=OK;
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"hdmi_vic=%d",hdmi_vic);
    switch(hdmi_vic) /*updating HDMI_VIC field in the VSI infoframes */
    {
    case HDI_HDMI_VIC_4Kx2K_30Hz:
        *vsi_3D_VIC_payload=SHIM_HDMI_VIC_4Kx2K_30Hz;/*4k x 2k @30hz*/
        break;
    case HDI_HDMI_VIC_4Kx2K_25Hz:
        *vsi_3D_VIC_payload=SHIM_HDMI_VIC_4Kx2K_25Hz; /*4k x 2k @25hz*/
        break;
    case HDI_HDMI_VIC_4Kx2K_24Hz:
        *vsi_3D_VIC_payload=SHIM_HDMI_VIC_4Kx2K_24Hz; /*4k x 2k @24hz*/
        break;
    case HDI_HDMI_VIC_4Kx2K_24Hz_SMPTE:
        *vsi_3D_VIC_payload=SHIM_HDMI_VIC_4Kx2K_24Hz_SMPTE; /*4k x 2k @24hz SMPTE*/
        break;
    default:
        status=HARDWARE_RESTRICTION;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"none of the above specified configuration is supported");
        return status;

    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_VIC to be configured=0x%x",*vsi_3D_VIC_payload);
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status=%d",status);
    return status;
}
/******************************************************************************
 * Function    :  SHIM_HDMI_3D_Structure_Configure
 * Description :  This API calculates the HDMI 3D structure data
 * Inputs      :  hdmi_3d_ext_data       -> HDI_HDMI_3D_EXT_DATA structure
 * Ouputs      :  vsi_3D_structure_payload -> contains corresponding CDI HDMI 3D structure data
 * Returns     :  OK on Success
 *      HARDWARE_RESTRICTION on Failure
 ******************************************************************************/
HDI_STATUS SHIM_HDMI_3D_Structure_Configure(HDI_HDMI_3D_EXT_DATA hdmi_3d_structure,uint8_t *vsi_3D_structure_payload)
{
    HDI_STATUS status=OK;
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"hdmi_3d_structure=%d",hdmi_3d_structure);
    switch(hdmi_3d_structure)
    {
    case HDI_HDMI_3D_STRUCTURE_FRAME_PACKING:
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_FRAME_PACKING;
        break;
    case HDI_HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE :
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE;
        break;
    case HDI_HDMI_3D_STRUCTURE_LINE_ALTERNATIVE :
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_LINE_ALTERNATIVE ;
        break;
    case HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL:
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL;
        break;
    case HDI_HDMI_3D_STRUCTURE_L_DEPTH:
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_L_DEPTH;
        break;
    case HDI_HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH :
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH ;
        break;
    case HDI_HDMI_3D_STRUCTURE_TOP_AND_BOTTOM:
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_TOP_AND_BOTTOM;
        break;
    case HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF:
        *vsi_3D_structure_payload=HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF;
        break;
    default:
        status=HARDWARE_RESTRICTION;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"none of the above specified configuration is supported");
        return status;
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI 3D structure to configure= 0x%x",*vsi_3D_structure_payload);
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status=%d",status);
    return status;

}

/******************************************************************************
 * Function    :  SHIM_HDMI_3D_Ext_Data_Configure
 * Description :  This API calculates the 3D EXT data
 * Inputs      :  hdmi_3d_ext_data       -> HDI_HDMI_3D_EXT_DATA structure
 * Ouputs      :  vsi_3D_Ext_payload -> contains corresponding CDI EXT data
 * Returns     :  OK on Success
 *      HARDWARE_RESTRICTION on Failure
 ******************************************************************************/
HDI_STATUS SHIM_HDMI_3D_Ext_Data_Configure (HDI_HDMI_3D_EXT_DATA hdmi_3d_ext_data,uint8_t *vsi_3D_Ext_payload)
{
    HDI_STATUS status=OK;
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"hdmi_3d_ext_data=%d",hdmi_3d_ext_data);
    switch(hdmi_3d_ext_data)
    {
    case HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00;
        break;
    case HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01;
        break;
    case HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10;
        break;
    case HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11;
        break;
    case HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R;
        break;
    case HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R;
        break;
    case HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R;
        break;
    case HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R:
        *vsi_3D_Ext_payload=HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R;
        break;
    default:
        status=HARDWARE_RESTRICTION;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"none of the above specified configuration is supported");
        return status;
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI 3D Ext to configure= 0x%x",*vsi_3D_Ext_payload);
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status=%d",status);
    return status;
}


static HDI_STATUS SHIM_ConfigureVSI(SHIM_HDMI_t *pHdmi,HDI_HDMI_VSI_CONFIG *vsi_config_p)
{
    int rv;
    HDMIVSIInfoframe hdmi_ConfigureVsi;/*HDMI VSI infoframe structure */
    uint8_t hdmi_vsiPayload[HDMI_VSI_PAYLOAD_MAX_LENGTH];/*pointer to hold VSI infoframe payload*/
    int payload_index=0;/*VSI infoframe payload index*/
    HDI_STATUS status=OK;
#if defined  SHIM_COMPILE_TIME_DEBUG_SUPPORT || defined SHIM_RUNTIME_DEBUG_SUPPORT
    int payload_length=0;/*VSI infoframe payload length*/
#endif
    do
    {
        if((vsi_config_p==NULL))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");
            status = PARAMETER_ERROR;
            break;
        }

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"videoformat=0x%x,3D structure=0x%x",vsi_config_p->hdmi_video_format,vsi_config_p->hdmi_3d_structure);

        hdmi_ConfigureVsi.payload=hdmi_vsiPayload; /*assigning the VSI payload to be configured */
        memset(hdmi_ConfigureVsi.payload,0,HDMI_VSI_PAYLOAD_MAX_LENGTH);/*memset the VSI infoframe strucure to 0 initially*/

        /*
        VSI payload structure
        | PB0  |            Checksum (bits 7 to 0) MW shall not send it to CDI. CDI will handle it
        |-----------------------------------------------------------------------------
        | PB1  |
        | PB2  |            24bit IEEE Registration Identifier (0x000C03)
        | PB3  |            ( least significant byte first )
        |---------------------------------------------------------------------------------
        | PB4  |          HDMI_Video_Format(bits 7,6,5) Rsvd(0) Rsvd(0) Rsvd(0) Rsvd(0) Rsvd(0)
        |----------------------------------------------------------------------------------
        | PB5  |          (Refer to HDMI Specification Version1.4a for HDMI VIC)
        |      |----------------------------------------------------------------------------
        |      |          3D_Structure Reserved(0) bits 7-4 -> used if PB4 is 0x40
        |------------------------------------------------------------------------------------
        | PB6  |          3D_Ext_Data Reserved(0) bits 7-4
        |-----------------------------------------------------------------------------------
        |  ..
        |------------------------------------------------------------------------------------
        | PB(Nv)|           Reserved (0)
        |-------------------------------------------------------------------------------------

        */

        /*updating the VSI infoframe*/
        hdmi_vsiPayload[payload_index++]=0x03;/*24 bit fixed IEEE registration identifier with LSB first*/
        hdmi_vsiPayload[payload_index++]=0x0C;
        hdmi_vsiPayload[payload_index++]=0x00;

        /*video format configuration*/
        if(pHdmi->caps.version>=HDMI_CAP_V1 && pHdmi->features&HDMI_FEATURE_INFOFRAME_VSI)
        {
            switch(vsi_config_p->hdmi_video_format)
            {
                case HDI_HDMI_EXTENDED_VIDEO_FORMAT:
                    hdmi_vsiPayload[payload_index++]=HDI_HDMI_EXTENDED_VIDEO_FORMAT << 5;/*4k x 2k */
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"video format to be configured=0x%x",hdmi_vsiPayload[payload_index-1]);
                    status=SHIM_HDMI_3D_VIC_Configure(vsi_config_p->hdmi_vic,&hdmi_vsiPayload[payload_index]);
                    if(status!=OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_VIC_Config failed with status=%d,exiting the function",status);
                        return status;
                    }
                    payload_index++;
                    break;
                case HDI_HDMI_3D_VIDEO_FORMAT:
                    hdmi_vsiPayload[payload_index++]=HDI_HDMI_3D_VIDEO_FORMAT << 5;/* 3D Video support */
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"video format to be configured=0x%x",hdmi_vsiPayload[payload_index-1]);
                    status=SHIM_HDMI_3D_Structure_Configure(vsi_config_p->hdmi_3d_structure,&hdmi_vsiPayload[payload_index]);
                    if(status!=OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_3D_Structure_Configure failed with status=%d, exiting the function",status);
                        return status;
                    }
                    payload_index++;
                    if ((vsi_config_p->hdmi_3d_structure>=HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF) && pHdmi->num3DExts!=0)
                    {
                        status=SHIM_HDMI_3D_Ext_Data_Configure(vsi_config_p->hdmi_3d_ext_data,&hdmi_vsiPayload[payload_index]);
                        if(status!=OK)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_3D_Ext_Data_Configure failed with status=%d,exiting the function",status);
                            break;
                        }
                        payload_index++;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"3D Exts not supported");
                    }
                    break;
                default:
                    hdmi_vsiPayload[payload_index++]=HDI_HDMI_BASIC_VIDEO_FORMAT << 5 ;/*Basic 2D video format*/
                    hdmi_vsiPayload[payload_index++]=HDMI_DEFAULT_VSI_DATA_BYTE;/*storing a value of 0 in the bytes 4 feild of vsi infoframe for 2D video format*/
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"video format to be configured=0x%x",hdmi_vsiPayload[payload_index-2]);
            }


            /*updating the VSI payload length */
            hdmi_ConfigureVsi.payloadLength=payload_index;/*VSI infoframe payload length*/

            /*printing the payload to be sent*/
#if defined  SHIM_COMPILE_TIME_DEBUG_SUPPORT || defined SHIM_RUNTIME_DEBUG_SUPPORT
            {

                char temp_buffer [MAX_PAYLOAD_BUFFER];
                UBYTE temp_len = 0;
                for(payload_length=0;payload_length<hdmi_ConfigureVsi.payloadLength && temp_len < sizeof (temp_buffer) - BYTES_PER_PAYLOAD_FIELD ;payload_length++)
                {
                    temp_len += sprintf(temp_buffer + temp_len,"%02x  ",hdmi_ConfigureVsi.payload[payload_length]);
                }
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"VSI Payload : %s",temp_buffer);

            }
#endif
            if(pHdmi->hdmi_state >= HDMI_READY)
            {
                rv=HDMI_IOCTL(pHdmi->fd,HDMI_SET_VSI_INFOFRAME,&hdmi_ConfigureVsi);
                if(rv<0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_VSI_INFOFRAME failed with retval=%d, errno=%d",rv,errno);
                    status=NOT_OK;
                }
               else
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IOCTL HDMI_SET_VSI_INFOFRAME successful");
                }
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NOT Transmitting VSI infoframes, current HDMI state =%d",pHdmi->hdmi_state);
                status=NOT_OK;
            }
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"driver does not have the capability to transmit VSI infoframes");
            status=FEATURE_NOT_SUPPORTED;
        }
    }while(FALSE);

    return status;
}


static HDI_STATUS  SHIM_SelectPreferedHDCPProtocol()
{
    uint8_t i;

    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDI_STATUS usRetVal = FEATURE_NOT_SUPPORTED;

    for (i=0;pHdmi->hdcp_protocol_list_mw[i] != HDISHIM_HDCP_NOT_SUPPORTED;i++)
    {
        if (pHdmi->hdcp_requested)
        {
            if ((pHdmi->curr_hdcp_protocol != pHdmi->hdcp_protocol_list_mw[i]) || (HDCP_AUTHENTICATING >  pHdmi->hdcp_state)  )
            {
                usRetVal = SHIM_IsHDCPProtocolSupportedByTV (pHdmi->hdcp_protocol_list_mw[i]);
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Protocol %s, Supported by TV : %s",(pHdmi->hdcp_protocol_list_mw[i] ==HDISHIM_HDCP_VER_2_2) ? "2.2" : (pHdmi->hdcp_protocol_list_mw[i] ==HDISHIM_HDCP_VER_1_X) ? "1.x":"Invalid",(usRetVal == 0)? "YES":"NO");
                if (usRetVal == OK)
                {
                    usRetVal = SHIM_SwitchHDCPProtocol(pHdmi->hdcp_protocol_list_mw[i]);
                    break;
                }
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Already in the Protocol %d, preferred order index is %d",pHdmi->curr_hdcp_protocol, i);
                usRetVal = OK;
                break;
            }
        }
    }

    return usRetVal;

}


static HDI_STATUS  SHIM_IsAnyHDCPProtocolSupportedByTV(void)
{
    uint8_t i;

    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDI_STATUS usRetVal = FEATURE_NOT_SUPPORTED;

    for (i=0;pHdmi->hdcp_protocol_list_mw[i] != HDISHIM_HDCP_NOT_SUPPORTED;i++)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"pHdmi->hdcp_protocol_list_mw[%d]  : %d, pHdmi->curr_hdcp_protoco : %d",i,pHdmi->hdcp_protocol_list_mw[i], pHdmi->curr_hdcp_protocol);

        usRetVal = SHIM_IsHDCPProtocolSupportedByTV (pHdmi->hdcp_protocol_list_mw[i]);
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Protocol %d, Supported by TV : %d",pHdmi->hdcp_protocol_list_mw[i],!usRetVal);
        if (usRetVal == OK)
        {
            break;
        }
    }

    return usRetVal;

}

static HDI_STATUS SHIM_SwitchHDCPProtocol (HDISHIM_HDCP_VER hdcp_protocol)
{
    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDI_STATUS usRetVal = FEATURE_NOT_SUPPORTED;

    usRetVal = SHIM_HDCP_Stop(pHdmi);

    if (usRetVal != 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP Stop Failed...");
    }

    pHdmi->curr_hdcp_protocol = hdcp_protocol;
    pHdmi->curr_hdcp_order_version = pHdmi->hdcp_order_version;
    usRetVal = SHIM_HDMI_HDCP_Start(pHdmi);

    if (usRetVal !=  0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP Start Failed...");
    }

    return usRetVal;


}

static HDI_STATUS SHIM_IsHDCPProtocolSupportedByTV(HDISHIM_HDCP_VER hdcp_protocol)
{
    HDI_STATUS usRetVal = FEATURE_NOT_SUPPORTED;
    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];
    do
    {
        switch(hdcp_protocol )
        {
            case HDISHIM_HDCP_VER_2_2:
                if (pHdmi->hdcp2version_reg & HDCP2_2_BITMASK_IN_HDCP2VERSION)
                {
                    usRetVal =  OK;
                }
                else
                {
                    usRetVal = NOT_OK;
                }
                break;

            case HDISHIM_HDCP_VER_1_X:
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
    if (pHdmi->bcapsRetrieval )
#else
    if (pHdmi->bstatusRetrieval)
#endif
                {
                    usRetVal =  OK;
                }
                else
                {
                    usRetVal = NOT_OK;
                }
                break;

            default:
                usRetVal = NOT_OK;
                break;
        }


    }while(0);

    return usRetVal;


}


static void SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(SHIM_HDMI_t *pHdmi)
{
    HDI_STATUS usRetVal = OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"hdcp_version : %#x  hdcp_version_tv : %d",pHdmi->hdcp_version,pHdmi->hdcp_version_tv );

    if ((pHdmi->hdcp_version == HDMI_SPEC_HDCP_2_2) && (pHdmi->hdcp_version_tv  < HDISHIM_HDCP_VER_2_2))
    {
        SHIM_HDMI_ReqHDCP2Version( pHdmi);
    }
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
    if(!pHdmi->bcapsRetrieval)
    {
        int BcapsRetryCnt=1;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Bcaps is unread, trying to Retrieve Bcaps");
        usRetVal= SHIM_HDMI_ReqBcaps(pHdmi,BcapsRetryCnt);

        if(!pHdmi->bcapsRetrieval)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Bcaps retrieval failed ,HDCP 1.x Not Supported ");
        }
    }
#else
    if(!pHdmi->bstatusRetrieval )
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"BStatus is unread, trying to Retrieve BStatus");
        usRetVal = SHIM_HDMI_ReqBStatus(pHdmi);
        if(usRetVal != OK  || !pHdmi->bstatusRetrieval)
        {
            pHdmi->bstatusRetrieval =FALSE;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"BStatus retrieval failed or   HDCP Reciever is not ready or active  ");
        }
    }
#endif

#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
    if (pHdmi->bcapsRetrieval )
#else
    if (pHdmi->bstatusRetrieval)
#endif
    {
        if (pHdmi->hdcp_version_tv  <  HDISHIM_HDCP_VER_1_X)
        {
            pHdmi->hdcp_version_tv = HDISHIM_HDCP_VER_1_X;
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Bcaps retrieval status : %d  Bstatus Retrieval status : %d, pHdmi->hdcp_version_tv : %d",pHdmi->bcapsRetrieval,pHdmi->bstatusRetrieval,pHdmi->hdcp_version_tv );


}

static void SHIM_HDMI_GetStbHDRCaps( uint8_t* stbHdrCaps)
{
    SHIM_HDMI_t *pHdmi=NULL;

    *stbHdrCaps = HDR_NOT_SUPPORTED;

    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"hdmi_version %02X features %02X ",pHdmi->hdmi_version,pHdmi->features);

    if((pHdmi->hdmi_version >= HDMI_SPEC_HDMI_2_0a) && (pHdmi->features & HDMI_FEATURE_HDR_SIGNALLING))
    {
        *stbHdrCaps = HDR_SUPPORTED;
    }
}

static void SHIM_HDMI_GetDisplayDeviceHDRCaps( uint8_t* displayHdrCaps)
{
    SHIM_HDMI_t *pHdmi=NULL;

    *displayHdrCaps = SHIM_HDMI_HDR_TYPE_NONE;

    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," pHdmi->presence %d HDR EOTF %02X",pHdmi->presence, pHdmi->eedid_hdr.EOTF);

    if((pHdmi->presence) && (pHdmi->eedid_hdr.EOTF))
    {
        if ( pHdmi->eedid_hdr.EOTF & HDR_EOTF_SMPTE_ST2084HDRLuminance )
        {
            *displayHdrCaps |= SHIM_HDMI_HDR_TYPE_HDR10;
        }

        if ( pHdmi->eedid_hdr.EOTF & HDR_EOTF_ARIBHDRLuminance)
        {
            *displayHdrCaps |= SHIM_HDMI_HDR_TYPE_HLG;
        }
    }
}

int SHIM_HDMI_STOP_Ext()
{
    int rv = NOT_OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    rv = SHIM_HDMI_Stop(&g_Hdmi[0],0);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

    return rv;
}

int SHIM_HDMI_START_Ext()
{
    int rv = NOT_OK;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    rv = SHIM_HDMI_Start(&g_Hdmi[0],0);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

    return rv;
}
#endif /* SHIM_HDMI_SUPPORT  */


HDI_STATUS HDISHIM_SetEEDIDPreference(UBYTE  enable)
{
    SHIM_HDMI_t *pHdmi=NULL;
    HDI_STATUS usRetVal = OK;
    HDMIPixelFormatAndColourDepth ColourDetail;
    UBYTE err;
    bool bAuthStart;
    USHORT portBit;

#ifdef SHIM_HDMI_SUPPORT
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Current Value : %u , New value : %u",pHdmi->eedid_preference,enable);

    if (pHdmi->eedid_preference == enable)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"returning OK, since there is no change in preference");
        return OK;
    }

    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore : %#x",err);
        return NOT_OK;
    }


    pHdmi->eedid_preference = enable;

    if (pHdmi->features & HDMI_FEATURE_COLOUR_DEPTH)
    {

        do
        {

            portBit = AV_PORT_TO_BIT(HDMI);

            if ((g_SHIM_reservedPorts & portBit) == 0)
            {
                usRetVal = OK;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Port not reserved, returning OK");
                break;
            }

            ColourDetail.bitsPerComponent = HDMI_COLOUR_DEPTH_8 | HDMI_COLOUR_DEPTH_10;

            usRetVal = SHIM_HDMI_GetPreferredPixelFormat(pHdmi,pHdmi->vic_cea861,
                                        &ColourDetail.bitsPerComponent,&ColourDetail.pixelFormat);

            if (usRetVal == NOT_OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Supported Pixel format for this resolution ");
                usRetVal = NOT_OK;
                break;
            }

            if ((pHdmi->colourDepth == ColourDetail.bitsPerComponent) && (pHdmi->pixelFormat == ColourDetail.pixelFormat))
            {
                usRetVal = OK;
                break;
            }
            pHdmi->colourDepth = ColourDetail.bitsPerComponent;
            pHdmi->pixelFormat = ColourDetail.pixelFormat;

            usRetVal = SHIM_HDMI_ReqColorimetry(pHdmi);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_ReqColorimetry returned %u", usRetVal);
                usRetVal = NOT_OK;
                break;
            }

            usRetVal = SHIM_HDMI_Stop(pHdmi, TRUE);
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Stop failed with retval=%d",usRetVal);
                return usRetVal;
            }
            pHdmi->running=FALSE;
            OSTimeDly(25);
            usRetVal = SHIM_HDMI_SetResolution(pHdmi);
            if(usRetVal == OK)
            {

                OSTimeDly(2); /* Revisit and remove if is not needed */

                /* Initiate HDCP authentication if HDCP encryption enabled before it went into Standby mode */
                if(pHdmi->hdcp_requested)
                {
                    pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;
                    /* Enable the HDCP Authorization only if Core requested */
                    bAuthStart=TRUE;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Enabling HDCP Authentication, as requested by CORE");
                }
                else
                {
                    pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                    bAuthStart= FALSE;
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabling HDCP Authentication, as requested by CORE");
                }

                usRetVal = SHIM_HDMI_Start(pHdmi,bAuthStart);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Start failed with retval=%d",usRetVal);
                }
            }
            if(usRetVal != OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SetResolution or SHIM_HDMI_Start failed");
            }
        }while(0);



    }

    OSSemPost(pHdmi->pSem);
#else
    usRetVal = HARDWARE_RESTRICTION;
#endif

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," usRetVal : %d\n",usRetVal);


    return usRetVal;
}

HDI_STATUS HDISHIM_ConfigureHDRSignalling (DEVICE_NO decoder, ULONG *hdrSupport)
{
    HDI_STATUS result = OK;

#ifdef SHIM_HDMI_SUPPORT
    int ret;
    SHIM_HDMI_t *pHdmi=NULL;

    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIM_ConfigureHDRSignalling: hdrSupport = %d\n", *hdrSupport);

    ret = HDMI_IOCTL(pHdmi->fd, HDMI_CONFIGURE_HDR_SIGNALLING, hdrSupport);
    if (ret != 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIM_ConfigureHDRSignalling: HDMI_CONFIGURE_HDR_SIGNALLING ioctl failed, errno = %d\n", errno);
        result = NOT_OK;
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIM_ConfigureHDRSignalling: HDMI_CONFIGURE_HDR_SIGNALLING ioctl SUCCESS, hdrSupport = %d\n", *hdrSupport);
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
#endif /* SHIM_HDMI_SUPPORT */

    return result;
}

HDI_STATUS HDISHIM_GetStbHDRCaps(UBYTE *stbHdrCaps)
{
    HDI_STATUS usRetVal = OK;

    *stbHdrCaps = 0;

#ifdef SHIM_HDMI_SUPPORT

    SHIM_HDMI_GetStbHDRCaps( stbHdrCaps);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"stbHdrCaps %02X",*stbHdrCaps);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usRetVal : %s",((usRetVal == OK)?"SUCCESS":"ERROR"));
#endif /* SHIM_HDMI_SUPPORT */
    return usRetVal;
}

HDI_STATUS HDISHIM_GetDisplayDeviceHDRCaps(UBYTE *displayHdrCaps)
{
    HDI_STATUS usRetVal = OK;

    *displayHdrCaps = 0;

#ifdef SHIM_HDMI_SUPPORT

    SHIM_HDMI_GetDisplayDeviceHDRCaps( displayHdrCaps);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"displayHdrCaps %02X",*displayHdrCaps);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"usRetVal : %s",((usRetVal == OK)?"SUCCESS":"ERROR"));
#endif /* SHIM_HDMI_SUPPORT */

    return usRetVal;
}

HDI_STATUS HDISHIM_GetStbHDCPCaps(HDISHIM_PL_HDCP_CAPABILITY *hdcp_caps)
{
    HDI_STATUS usRetVal = OK;
    HDI_DEVICE_CAPABILITY stbHdcpCaps;

#ifdef SHIM_HDMI_SUPPORT

    SHIM_HDMI_GetDeviceCapability (SHIM_HDMI_DEVICE_0,&stbHdcpCaps);
    if(stbHdcpCaps.version == 2)
    {
        hdcp_caps->hdcp_major_ver = stbHdcpCaps.device_info.hdmi_info_v2.hdcp_version_major;
        hdcp_caps->hdcp_minor_ver = stbHdcpCaps.device_info.hdmi_info_v2.hdcp_version_minor;
    }
    else if(stbHdcpCaps.version == 1)
    {
        hdcp_caps->hdcp_major_ver = stbHdcpCaps.device_info.hdmi_info_v1.hdcp_version_major;
        hdcp_caps->hdcp_minor_ver = stbHdcpCaps.device_info.hdmi_info_v1.hdcp_version_minor;
    }
    else
    {
        hdcp_caps->hdcp_major_ver = 0;
        hdcp_caps->hdcp_minor_ver = 0;
    }

    if(hdcp_caps->hdcp_major_ver > 0)
    {
        hdcp_caps->is_srm_supported = TRUE;
        hdcp_caps->is_hdcp_supported = TRUE;
    }
    else
    {
        hdcp_caps->is_srm_supported = FALSE;
        hdcp_caps->is_hdcp_supported = FALSE;
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"major:%d minor:%d",hdcp_caps->hdcp_major_ver,hdcp_caps->hdcp_minor_ver);

#endif /* SHIM_HDMI_SUPPORT */
    return usRetVal;
}


HDI_STATUS HDISHIM_SetHDCPProtocolOrder (HDISHIM_HDCP_VER *hdcp_protocol_list)
{

    HDI_STATUS usRetVal = FEATURE_NOT_SUPPORTED;
    UBYTE os_err = OS_NO_ERR;

#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    int8_t i;

    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"  ");

    if (pHdmi->hdcp_version < HDMI_SPEC_HDCP_2_2)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Interface is not available for STB with HDCP1.x protocol only");
        return NOT_OK;
    }

    if (NULL == hdcp_protocol_list)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error ");
        return PARAMETER_ERROR;
    }

    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
        return NOT_OK;
    }

    i= -1;
    do
    {
        i++;
        if (hdcp_protocol_list[i] != pHdmi->hdcp_protocol_list_mw[i])
        {
            pHdmi->hdcp_protocol_list_mw[i] = hdcp_protocol_list[i] ;
            pHdmi->hdcp_order_version++;
        }

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Protocol [%d] = %d",i , hdcp_protocol_list[i]);

    }while (hdcp_protocol_list[i] != HDISHIM_HDCP_NOT_SUPPORTED);


    if ((i==0) && (hdcp_protocol_list[0] == HDISHIM_HDCP_VER_2_2))
    {
        pHdmi->csm_type = SHIM_HDCP2_2_PREFERRED_CSM_TYPE;
    }
    else
    {
        pHdmi->csm_type = 0; /* Default csm shall be type 0, shall be restricted only for HDCP2.2 */
    }

    if ((pHdmi->hdcp_requested) && (pHdmi->hdcp_order_version != pHdmi->curr_hdcp_order_version))
    {
        usRetVal = SHIM_HDMI_WriteFifo(SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST);

        if(usRetVal != OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_WriteFifo failed %d", usRetVal);
        }
    }

    OSSemPost(pHdmi->pSem);


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"usRetVal : %d",usRetVal);
#endif

    return usRetVal;

}



/******************************************************************************
 * Function    :  HDIEnableHDCPXt
 * Description :  This API Enables HDCP on HDMI Interface. Subsequent data transmission will be protected and encrypted
 * Inputs      :  decoder     -> Decoder Information
 *                port        -> AVport Information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 *      PARAMETER_ERROR on invalid input
 *      HARDWARE_RESTRICTION if the port is not HDMI/DVI or it is not reserved
 ******************************************************************************/
HDI_STATUS HDIEnableHDCPXt (DEVICE_NO decoder, AV_PORT port)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
    UBYTE err;
    OS_STATUS osStatus;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;
    HDI_PL_HDCP_STATUS_XT    hdcpStateStatusPl;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," decoder=%d port=%d ",decoder,port);
    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
        hdcpContentProtectionStatusPl.decoder = decoder;
        hdcpContentProtectionStatusPl.port_affected = HDMI;
        hdcpStateStatusPl.av_port = HDMI;
        hdcpStateStatusPl.decoder = decoder;

        if(!IS_AV_PORT(port))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
            {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }


        SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(pHdmi);

        if (SHIM_IsAnyHDCPProtocolSupportedByTV() != OK)
        {
            usRetVal = FEATURE_NOT_SUPPORTED;
            break;
        }


        /* This is done to avoid the hdcp authentication if its not requested by core */
        /* Setting this flag indicates that the hdcp is enabled by CORE */
        pHdmi->hdcp_requested= TRUE;

        if (pHdmi->curr_hdcp_protocol == HDISHIM_HDCP_NOT_SUPPORTED)
        {
            hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->hdcp_protocol_list_mw[0];
        }
        else
        {
            hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;
        }
            if(!(SHIM_AV_Get_Port_Reserve_Status(port)))
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
                usRetVal = PORT_ERROR;
            }
            else if(pHdmi->running!= true)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not running");

                if(pHdmi->hdmi_standby)
                {
                    pHdmi->hdcp_encryption= HDCP_ENCRYPTION_ENABLED;
                }
                pHdmi->hdcp_retry_attempts = MAX_HDCP_AUTH_FAILURE_RETRIES;

                /* Post HDCP AUTHENTICATED to core for the first time after a hotplug */
                if (pHdmi->hdcp_failed == false)
                {
                    hdcpContentProtectionStatusPl.status = HDI_HDCP_OK;

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting Authenticated event since HDCP is enabled for the first time");
                    osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                                             &hdcpContentProtectionStatusPl,
                                         sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                    if(osStatus != OS_NO_ERR)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore failed %d",osStatus);
                    }

                }
                usRetVal = OK;

            }
            else if(pHdmi->hdcp_encryption == HDCP_ENCRYPTION_ENABLED)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Encryption ALREADY ENABLED");
                pHdmi->hdcpEnabled = true;
                pHdmi->hdcp_encryption = HDCP_ENCRYPTION_ENABLED;
                hdcpContentProtectionStatusPl.status = HDI_HDCP_OK;
                hdcpStateStatusPl.hdcp_state=HDCP_A4_AUTHENTICATED;

                osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
            &hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                if(osStatus != OS_NO_ERR)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                }
                osStatus = OSQPostToCore(HDI_EV_HDCP_STATUS_XT,
                &hdcpStateStatusPl, sizeof(HDI_PL_HDCP_STATUS_XT));
                if(osStatus != OS_NO_ERR)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                }
                usRetVal = OK;
            }
            else if(pHdmi->hdcp_state != HDCP_AUTHENTICATING)
            {
                usRetVal = SHIM_HDMI_WriteFifo(SHIM_HDMI_POLL_WAKE_UP_HDCP_START_REQUEST);

                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_WriteFifo failed %d", usRetVal);
                }
                /* Post HDCP AUTHENTICATED to core for the first time after a hotplug */
                if (pHdmi->hdcp_failed == FALSE)
                {
                    hdcpContentProtectionStatusPl.status = HDI_HDCP_OK;

                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting Authenticated event since HDCP is enabled for the first time");
                    osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                                            &hdcpContentProtectionStatusPl,
                                        sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                    if(osStatus != OS_NO_ERR)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore failed %d", osStatus);
                    }

                }

            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Authentication in Progress");
                usRetVal = OK;
            }

    }while(0);

    if (err == OS_NO_ERR)
    {
        OSSemPost(pHdmi->pSem);

    }
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif /*SHIM_HDMI_SUPPORT && SHIM_HDMI_HDCP_SUPPORT*/

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status =%u",usRetVal);
    return usRetVal;

}

/******************************************************************************
 * Function    :  HDIDisableHDCPXt
 * Description :  This API used to Disable HDCP on HDMI Interface. Subsequent data transmission will not be protected and encrypted
 * Inputs      :  decoder     -> Decoder Information
 *                port        -> AVport Information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 *      PARAMETER_ERROR on invalid input
 *      HARDWARE_RESTRICTION if the port is not HDMI/DVI or it is not reserved
 ******************************************************************************/

HDI_STATUS HDIDisableHDCPXt (DEVICE_NO decoder, AV_PORT port)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
    int rv;
    UBYTE err;
    bool bDisableHDCP=FALSE;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Entry: decoder=%d port=%d",decoder,port);

    do
    {

        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if(!IS_AV_PORT(port))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error");
            usRetVal =  HARDWARE_RESTRICTION;
            break;
        }


        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }
        else
        {
            if (!(SHIM_AV_Get_Port_Reserve_Status(port)))
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not Reserved");
                OSSemPost(pHdmi->pSem);
                return PORT_ERROR;
            }

            /* HDCP is not disabled now ,if HDMI TV Supports HDCP. But clearing the flag tells that HDCP need not be
                deliberately enabled again (i.e incase of standby scenarios), unless requested by core */
#ifndef SHIM_HDCP_ALWAYS_ON
            pHdmi->hdcp_requested= FALSE;
#endif

#ifdef SHIM_HDMI_STANDBY_SUPPORTED
            if(pHdmi->hdmi_standby)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"STB in STANDBY mode");
                OSSemPost(pHdmi->pSem);
                return OK;
            }
#endif

            if(pHdmi->running != true)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not running");
                OSSemPost(pHdmi->pSem);
                return NOT_OK;
            }

#if (defined SHIM_HDMI_HDCP_CONTROL_WITH_CCI) && (!defined SHIM_HDCP_ALWAYS_ON)
            /* Disabling HDCP according to the CCI */
            bDisableHDCP =TRUE;
#else
             /*
              *Once HDCP is enabled and receiver supports HDCP, It will retain the state and won't be disabled
              * even it has switched to HDCP disabled channel.
              * This has implemented for DBS
              */
            bDisableHDCP=FALSE;
            if(!pHdmi->bRxHDCPSupport)
            {
                /*
                 * If Reciever (TV) doesn't support HDCP then it will stop HDCP encryption and authentication
                 * when Middleware request to disable HDCP.
                 */
                bDisableHDCP =TRUE;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI Reciever doesn't support HDCP");
            }
#endif
            if(bDisableHDCP)
            {
                rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_CONNECTION_STATUS, &pHdmi->status);
                if(rv == -1)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_CONNECTION_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                }

                if (!(pHdmi->status.powered && pHdmi->status.attached))
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI Cable Unplugged");
                   usRetVal = OK;
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"STOPPING ENCRYPTION");
                    if(pHdmi->hdcp_encryption == HDCP_ENCRYPTION_ENABLED)
                    {
                        rv = HDMI_IOCTL (pHdmi->fd, HDMI_HDCP_ENCRYPTION_CONTROL, FALSE);
                        if(errno == ECONNRESET)
                        {
                            pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                            pHdmi->LinkIntegrityCount++;
                            if(OK == SHIM_HDMI_HdcpRestart(pHdmi))
                            {
                                usRetVal = OK;
                            }
                            else
                            {
                                usRetVal = NOT_OK;
                                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"STOPPING ENCRYPTION");
                            }
                        }
                        else if(rv < 0)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_ENCRYPTION_CONTROL (disable) ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                            usRetVal = NOT_OK;
                        }
                    }
                    if(( pHdmi->hdcp_state == HDCP_AUTHENTICATED || pHdmi->hdcp_state == HDCP_AUTHENTICATING) && (usRetVal != NOT_OK))
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_ENCRYPTION_CONTROL Disabled");
                        pHdmi->hdcpEnabled = false;
                        pHdmi->hdcp_encryption = HDCP_ENCRYPTION_DISABLED;
                        rv = HDMI_IOCTL(pHdmi->fd,HDMI_HDCP_STOP_AUTHENTICATION,NULL);
                        if(rv < 0)
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_STOP_AUTHENTICATION ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                            usRetVal = NOT_OK;
                        }
                        else
                        {
                            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_STOP_AUTHENTICATION ioctl Success");
                            usRetVal = OK;
                            pHdmi->hdcp_state = HDCP_DISABLED;
                            SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, pHdmi->hdcp_state);
                        }
                    }

                }
            }
            else
            {
                usRetVal = OK;
            }

            OSSemPost(pHdmi->pSem);
        }

    }while(0);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif  /*SHIM_HDMI_SUPPORT && SHIM_HDMI_HDCP_SUPPORT*/

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status %u\n",usRetVal);
    return usRetVal;

}

HDISHIM_HDCP_VER HDISHIM_CurrHDCPProtocol(void)
{
    HDISHIM_HDCP_VER curr_hdcp_protocol = HDISHIM_HDCP_NOT_SUPPORTED;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];

    if (NULL != pHdmi)
    {
        curr_hdcp_protocol = pHdmi->curr_hdcp_protocol;
    }
#endif  /* #if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT) */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"curr_hdcp_protocol %u\n",curr_hdcp_protocol);
    return curr_hdcp_protocol;
}

HDI_STATUS HDISHIM_GetSinkHDCPSupportEx(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDCP_VER *sink_hdcp_ver)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
 //   int rv;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d port=%d",decoder,port);
    do
    {
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port or port is not supported");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }
        if(sink_hdcp_ver == NULL)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter passed");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        *sink_hdcp_ver = HDISHIM_HDCP_NOT_SUPPORTED;

        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(HDMI)))
        {
            usRetVal = PORT_ERROR;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP IS NOT SUPPORTED ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI IS RUNNING. Checking for HDCP Support ");

            SHIM_HDMI_IdentifyHDCPProtocolSupportByTV(pHdmi);

            *sink_hdcp_ver = pHdmi->hdcp_version_tv;

        }
    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"status = %d , supported protocol : %d",usRetVal,*sink_hdcp_ver);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP/HDMI SUPPORT in SHIM");
    usRetVal = FEATURE_NOT_SUPPORTED;
#endif  /* #if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT) */
    return usRetVal;
}


HDI_STATUS HDISHIM_GetSinkHDCPSupport(DEVICE_NO decoder, AV_PORT port,BOOLEAN *is_hdcp_supported)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
    int rv;
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d port=%d",decoder,port);
    do
    {
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port or port is not supported");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }
        if(is_hdcp_supported == NULL)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter passed");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        *is_hdcp_supported = FALSE;

        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(HDMI)))
        {
            usRetVal = PORT_ERROR;
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP IS NOT SUPPORTED ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI IS RUNNING. Checking for HDCP Support ");
#ifndef SHIM_HDMI_HDCP_CTS_COMPLIANCE
            if(!pHdmi->bcapsRetrieval)
            {
                int BcapsRetryCnt=1;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"trying to Retrieve Bcaps");
                rv = SHIM_HDMI_ReqBcaps(pHdmi,BcapsRetryCnt);

                if(!pHdmi->bcapsRetrieval)
                {
                    if (pHdmi->running == FALSE)
                    {
                        usRetVal = NOT_OK;
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Bcaps retrieval failed and HDMI is in standby state, so returning NOT_OK");
                        break;
                    }
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Bcaps retrieval failed ,HDCP Not Supported ");
                    break;
                }
                *is_hdcp_supported = TRUE;
            }
#else
            if(!pHdmi->bstatusRetrieval )
            {
                rv = SHIM_HDMI_ReqBStatus(pHdmi);
                if(!pHdmi->bstatusRetrieval)
                {
                    if (pHdmi->running == FALSE)
                    {
                        usRetVal = NOT_OK;
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"BStatus retrieval failed and HDMI is in standby state, so returning NOT_OK");
                        break;
                    }
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"BStatus retrieval failed or HDCP Reciever is not ready or active  ");
                    break;
                }
                *is_hdcp_supported = TRUE;
            }
#endif
            else
            {
                *is_hdcp_supported = TRUE;
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI IS RUNNING. HDCP is  Supported ");
            }
        }
    }while(0);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"status = %d ",usRetVal);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP/HDMI SUPPORT in SHIM");
    usRetVal = FEATURE_NOT_SUPPORTED;
#endif  /* #if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT) */
    return usRetVal;
}

HDI_STATUS HDISHIM_GetHDMIPortConfig(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDMI_PortConfig *hdmi_status)
{
    HDI_STATUS usRetVal = OK;

#if defined(SHIM_HDMI_SUPPORT)

    SHIM_HDMI_t *pHdmi=NULL;
    UBYTE err = OS_SEM_ERR;

    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if(!IS_AV_PORT(port))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if (NULL == hdmi_status)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port or port is not supported");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }

        if(!(SHIM_AV_Get_Port_Reserve_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
            usRetVal = PORT_ERROR;
            break;
        }
        else if(pHdmi->running != true)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not Running");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        hdmi_status->colour_depth = CDI_TO_SHIM_COLOR_DEPTH(pHdmi->colourDepth);
        hdmi_status->pixelformat = CDI_TO_SHIM_PIXEL_FORMAT(pHdmi->pixelFormat);
        hdmi_status->protocol = pHdmi->protocol;
        hdmi_status->version = pHdmi->hdmi_version;


        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ColorDepth : %#x  PixelFormat: %#x  Protocol : %d (0 - DVI, 1-HDMI)  hdmi version : %#x",
            hdmi_status->colour_depth, hdmi_status->pixelformat, hdmi_status->protocol, hdmi_status->version);

    }while(0);

    if(err==OS_NO_ERR)
    {
        OSSemPost(pHdmi->pSem);
    }
#endif

    return usRetVal;
}

HDI_STATUS HDISHIM_GetHDCPStatusXtEx (DEVICE_NO decoder, AV_PORT port, HDCP_STATE_EX *xmit_state,
        USHORT *bstatus, BOOLEAN *copy_protected, HDISHIM_HDCP_VER  *hdcp_ver)

{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];
    int rv;
    uint8_t  hdcpStatus;
    UBYTE err = OS_SEM_ERR;
    OS_STATUS osStatus;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d port=%d",decoder,port);

    hdcpContentProtectionStatusPl.decoder=decoder;
    hdcpContentProtectionStatusPl.port_affected=HDMI;
    hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;

    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if(!IS_AV_PORT(port))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if((xmit_state == NULL) || (bstatus == NULL) || (copy_protected == NULL) || (hdcp_ver == NULL))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL parameter");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port or port is not supported");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }

        if(!(SHIM_AV_Get_Port_Reserve_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
            usRetVal = PORT_ERROR;
            break;
        }
        else if(pHdmi->running != true)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not Running");
            usRetVal = NOT_OK;
            break;
        }
        else if(pHdmi->hdcpEnabled == false)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI HDCP state is Disabled");
            usRetVal = NOT_OK;
            break;
        }
        else if(pHdmi->hdmi_state < HDMI_AV_RUNNING)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI state is not Running Super State");
            usRetVal = NOT_OK;
            break;
        }

        *hdcp_ver = pHdmi->curr_hdcp_protocol;

        usRetVal = SHIM_IsHDCPProtocolSupportedByTV(pHdmi->curr_hdcp_protocol);

        if (usRetVal != OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP Not Supported");
            hdcpContentProtectionStatusPl.status=HDI_HDCP_RX_NO_HDCP_SUPPORT;
            osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                                    &hdcpContentProtectionStatusPl,
                                    sizeof(HDI_PL_COPY_PROTECTION_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
            }
            usRetVal = OK;
            xmit_state->hdcp_1_x_state = HDCP_A0_WT_4_ACTIVE_RX;
            *copy_protected = false;
            break;
        }
        else
        {
            rv = HDMI_IOCTL (pHdmi->fd, HDMI_HDCP_GET_STATUS, &hdcpStatus);
            if(rv == -1)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_GET_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_GET_STATUS and Status =%x",hdcpStatus);
                if((pHdmi->hdcpEnabled) && (pHdmi->hdcp_encryption == HDCP_ENCRYPTION_ENABLED))
                {
                    *copy_protected = true;
                }
                switch(hdcpStatus)
                {
                case HDMI_STATUS_AUTHENTICATED:
                    if (pHdmi->curr_hdcp_protocol == HDISHIM_HDCP_VER_1_X)
                    {
                        xmit_state->hdcp_1_x_state  = HDCP_A4_AUTHENTICATED;
                    }
                    else
                    {
                        xmit_state->hdcp_2_2_state= SHIM_HDCP_A5_AUTHENTICATED;
                    }
                    break;
                case HDMI_STATUS_NOT_AUTHENTICATED:
                case HDMI_STATUS_NOT_AUTHENTICATED_KSV_INVALID:
                case HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_FAILED:
                case HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_NO_ACK:
                case HDMI_STATUS_AUTHENTICATION_DISABLED:
                case HDMI_STATUS_REAUTH_REQ:

                    if (pHdmi->curr_hdcp_protocol == HDISHIM_HDCP_VER_1_X)
                    {
                        xmit_state->hdcp_1_x_state  = HDCP_A0_WT_4_ACTIVE_RX;
                    }
                    else
                    {
                        xmit_state->hdcp_2_2_state= SHIM_HDCP_A0_KNOWN_HDCP_CAP_RX;
                    }
                    break;

                case HDMI_STATUS_NOT_AUTHENTICATED_KSV_REVOKED:
                    xmit_state->hdcp_1_x_state  = HDCP_A1_EXCHANGE_KSV; /* Event is applicable only for HDCP1.x */
                    break;

                default:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unrecognised xmitState %d", hdcpStatus);
                    usRetVal=NOT_OK;
                    break;
                }
            }
        }
    }while(0);

    if(err==OS_NO_ERR)
    {
        OSSemPost(pHdmi->pSem);
    }
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif /*SHIM_HDMI_SUPPORT && SHIM_HDMI_HDCP_SUPPORT*/

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status %d",usRetVal);
    return usRetVal;

}


/******************************************************************************
 * Function    :  HDIGetHDCPStatusXt
 * Description :  This API is used to retrieve the HDCP status of the HDMI device
 * Inputs      :  decoder     -> Decoder Information
 *                port        -> AVport Information
 *      xmit_state  -> pointer to hold HDCP state information
 *                bstatus     -> pointer to hold bstatus register information
 *                copy_protected -> pointer to hold copy protection flag
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 *      PARAMETER_ERROR on invalid input
 *      HARDWARE_RESTRICTION if the port is not HDMI/DVI or it is not reserved
 ******************************************************************************/

HDI_STATUS HDIGetHDCPStatusXt (DEVICE_NO decoder, AV_PORT port, HDCP_STATE *xmit_state, USHORT *bstatus, BOOLEAN *copy_protected)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_HDCP_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
    int rv;
    uint8_t  hdcpStatus;
    UBYTE err = OS_SEM_ERR;
    OS_STATUS osStatus;
    HDI_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d port=%d",decoder,port);

    hdcpContentProtectionStatusPl.decoder=decoder;
    hdcpContentProtectionStatusPl.port_affected=HDMI;

    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if(!IS_AV_PORT(port))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if((xmit_state == NULL) || (bstatus == NULL) || (copy_protected == NULL))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL parameter");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port or port is not supported");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }

        if(!(SHIM_AV_Get_Port_Reserve_Status(port)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
            usRetVal = PORT_ERROR;
            break;
        }
        else if(pHdmi->running != true)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not Running");
            usRetVal = NOT_OK;
            break;
        }
        else if(pHdmi->hdcpEnabled == false)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI HDCP state is Disabled");
            usRetVal = NOT_OK;
            break;
        }
        else if(pHdmi->hdmi_state < HDMI_AV_RUNNING)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI state is not Running Super State");
            usRetVal = NOT_OK;
            break;
        }
#ifndef  SHIM_HDMI_HDCP_CTS_COMPLIANCE
        if(!pHdmi->bcapsRetrieval)
#else
        if(!pHdmi->bstatusRetrieval)
#endif
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP Not Supported");
            hdcpContentProtectionStatusPl.status=HDI_HDCP_RX_NO_HDCP_SUPPORT;
            osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                                    &hdcpContentProtectionStatusPl,
                                    sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
            if(osStatus != OS_NO_ERR)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
            }
            usRetVal = OK;
            *xmit_state = HDCP_A0_WT_4_ACTIVE_RX;
            break;
        }
        else
        {
            rv = HDMI_IOCTL (pHdmi->fd, HDMI_HDCP_GET_STATUS, &hdcpStatus);
            if(rv == -1)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_GET_STATUS ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                usRetVal = NOT_OK;
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_GET_STATUS and Status =%x",hdcpStatus);
                if((pHdmi->hdcpEnabled) && (pHdmi->hdcp_encryption == HDCP_ENCRYPTION_ENABLED))
                {
                    *copy_protected = true;
                }

                switch(hdcpStatus)
                {
                case HDMI_STATUS_AUTHENTICATED:
                    *xmit_state = HDCP_A4_AUTHENTICATED;
                    break;
                case HDMI_STATUS_NOT_AUTHENTICATED:
                    *xmit_state = HDCP_A0_WT_4_ACTIVE_RX;
                    break;
                case HDMI_STATUS_NOT_AUTHENTICATED_KSV_INVALID:
                    *xmit_state = HDCP_A0_WT_4_ACTIVE_RX;
                    break;
                case HDMI_STATUS_NOT_AUTHENTICATED_KSV_REVOKED:
                    *xmit_state = HDCP_A1_EXCHANGE_KSV;
                    break;
                case HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_FAILED:
                case HDMI_STATUS_NOT_AUTHENTICATED_LINK_INTEGRITY_NO_ACK:
                    *xmit_state = HDCP_A0_WT_4_ACTIVE_RX;
                    break;
                case HDMI_STATUS_AUTHENTICATION_DISABLED:
                    *xmit_state = HDCP_A0_WT_4_ACTIVE_RX;
                    break;
                default:
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unrecognised xmitState %d", hdcpStatus);
                    usRetVal=NOT_OK;
                    break;
                }
            }
        }
    }while(0);

    if(err==OS_NO_ERR)
    {
        OSSemPost(pHdmi->pSem);
    }
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDCP SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif /*SHIM_HDMI_SUPPORT && SHIM_HDMI_HDCP_SUPPORT*/

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status %d",usRetVal);
    return usRetVal;

}


/******************************************************************************
 * Function    :  HDIGetEEDIDBlockXt
 * Description :  This API extracts the information of the specified EEDID block
 * Inputs      :  decoder     -> Decoder Information
 *                port        -> AVport Information
 *                block_number-> EEDID Block number to be extracted
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIGetEEDIDBlockXt (DEVICE_NO decoder, AV_PORT port, USHORT block_number)
{
    HDI_STATUS usRetVal = OK;
#if defined(SHIM_HDMI_SUPPORT)
    SHIM_HDMI_t *pHdmi=NULL;
    int rv;
    HDMIGetEEDIDBlock eedidBlock;
    void *pBuffer;
    UBYTE err=OS_NO_ERR;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d port=%d block_num=%d",decoder,port,block_number);

    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);

    do
    {
        /* do parameter checking here */
        if(!IS_AV_PORT(port))
        {
            usRetVal =  PARAMETER_ERROR;
            break;
        }

        if(!IS_HDMIDVI_PORT(port) || !(SHIM_AV_Get_Decoder_Port_Status(port)))
        {
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }
        if(block_number > 254)
        {
            usRetVal = PARAMETER_ERROR;
        }

        if(err!=OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
        }
        else
        {
            if(!(SHIM_AV_Get_Port_Reserve_Status(port)))
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
                usRetVal = PORT_ERROR;
            }
            else if(!pHdmi->presence)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not present");
                usRetVal = NOT_OK;
            }
            else
            {
                if(block_number <= SHIM_HDMI_EEDID_MAX_CACHE_BLOCKS)
                {
                    eedidBlock = pHdmi->gEEDID[(uint32_t)block_number];
                }
                else
                {
                    if((pHdmi->hdmi_state != HDMI_MONITOR) &&
                       (pHdmi->hdmi_state != HDMI_TRANSITIONING))
                    {
                    eedidBlock.blockNumber = (uint32_t)block_number;
                    eedidBlock.timeOut = 30;
                    if (pHdmi->caps.version >= HDMI_CAP_V2)
                    {
                        rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_EEDID_BLOCK_EX, &eedidBlock);
                    }
                    else
                    {
                        rv = HDMI_IOCTL (pHdmi->fd, HDMI_GET_EEDID_BLOCK, &eedidBlock);
                    }
                    if(rv == -1)
                    {
                        pHdmi->edidRetrieval = false;
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_EEDID_BLOCK ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                        usRetVal = NOT_OK;
                        OSSemPost(pHdmi->pSem);
                        break;
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_GET_EEDID_BLOCK success");
                        }
                    }
                    else
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_GET_EEDID_BLOCK invoked in wrong state");
                    }
                }

                pHdmi->edidRetrieval = true;
                usRetVal = CORERequestEEDIDBufferXt((USHORT)HDMI_EEDID_BLOCK_SIZE, &pBuffer);
                if(usRetVal != OK)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORERequestEEDIDBufferXt Failed and returned %u", usRetVal);
                    usRetVal = NOT_OK;
                }
                else
                {
                    memcpy(pBuffer, eedidBlock.eedid, HDMI_EEDID_BLOCK_SIZE);
                    usRetVal = COREReceivedEEDID(HDMI_EEDID_BLOCK_SIZE, pBuffer);
                    if(usRetVal != OK)
                    {
                        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORERequestEEDIDBufferXt returned %u", usRetVal);
                        usRetVal = NOT_OK;
                    }
                }
            }
            OSSemPost(pHdmi->pSem);
        }

    }while(0);

#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDMI SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif /*SHIM_HDMI_SUPPORT */

#ifdef ENABLE_SECURE_DATA
    if (usRetVal != OK)
    {
        CoreSendEDIDStatus(usRetVal);
    }
#endif /* ENABLE_SECURE_DATA  */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status =%u",usRetVal);
    return usRetVal;
}

/******************************************************************************
 * Function    :  HDISendSRMList
 * Description :  This API send the Service Newablity Messages to the HDMI device
 * Inputs      :  pSrm        -> pointer to the Service Newablity Message list
 *                ulSize      -> size of the message
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISendSRMList(void *pSrm, ULONG ulSize)
{
    HDI_STATUS usRetVal = OK;
#ifdef SHIM_HDMI_SUPPORT
    SHIM_HDMI_t *pHdmi=NULL;
    int rv;
    DigitalCPSrm srmList;
    UBYTE err;
    OS_STATUS osStatus;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT hdcpContentProtectionStatusPl;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    hdcpContentProtectionStatusPl.decoder=DEC_0;
    hdcpContentProtectionStatusPl.port_affected=HDMI;
    hdcpContentProtectionStatusPl.hdcp_protocol = pHdmi->curr_hdcp_protocol;
    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if((pSrm == NULL) || (ulSize==0) )
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);

        if(err!=OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
        }
        else
        {
            if(!pHdmi->bcapsRetrieval)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDCP Not Supported");
                hdcpContentProtectionStatusPl.status=HDI_HDCP_RX_NO_HDCP_SUPPORT;
                osStatus = OSQPostToCore(HDI_EV_COPY_PROTECTION_STATUS_XT,
                      &hdcpContentProtectionStatusPl, sizeof(HDISHIM_PL_COPY_PROTECTION_STATUS_XT));
                if(osStatus != OS_NO_ERR)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                }


                usRetVal = OK;
                break;
            }

            if(pHdmi->presence != true)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not present");
                usRetVal = NOT_OK;
            }
            else
            {
                srmList.data = pSrm;
                srmList.length = ulSize;
                rv = HDMI_IOCTL (pHdmi->fd, HDMI_HDCP_SEND_SRM_LIST, &srmList);
                if(rv == -1)
                {
                   HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_HDCP_SEND_SRM_LIST ioctl failed, Error message :: %s (errno = %d)",strerror(errno),errno);
                   usRetVal = NOT_OK;
                }
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_HDCP_SEND_SRM_LIST");
            }
            OSSemPost(pHdmi->pSem);

        }

    }while(0);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Oops !! NO HDMI SUPPORT in SHIM");
    usRetVal = OK;
    /* usRetVal = HARDWARE_RESTRICTION; */
#endif /*SHIM_HDMI_SUPPORT */
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status=%u",usRetVal);
    return usRetVal;

}

/******************************************************************************
 * Function    :  SHIM_HDMI_Get_StandByMode_Status
 * Description :  This API retrieve the status of HDMI Standby Mode
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  TRUE if HDMI is in standby
 *      FALSE if HDMI is not in standby
 ******************************************************************************/

BOOLEAN SHIM_HDMI_Get_StandByMode_Status (void)
{
    bool bStandbyStatus = false;
   /* Retrive Hdmi standby status of the specified HDMI device */
#if defined(SHIM_HDMI_SUPPORT) && defined(SHIM_HDMI_STANDBY_SUPPORTED)
    UBYTE os_err;
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    OSSemPend(pHdmi->phdmiStbySem,OS_NO_TIMEOUT,&os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
    }
    bStandbyStatus = pHdmi->hdmi_standby;

    OSSemPost(pHdmi->phdmiStbySem);
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    bStandbyStatus = false;
#endif
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status %u",bStandbyStatus);
    return bStandbyStatus;
}
/******************************************************************************
 * Function    :  GetReceiverAudioSupport
 * Description :  This API retrieve the status of HDMI Receiver(HDTV) AC3 Support
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  TRUE if HDMI Receiver(HDTV) supports AC3
 *      FALSE if HDMI Receiver(HDTV) doesn't support AC3
 ******************************************************************************/

BOOLEAN GetReceiverAudioSupport(void)
{
    BOOLEAN bHDTV_AC3Support=FALSE;
#ifdef SHIM_HDMI_SUPPORT
    UBYTE os_err;
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
    }
    bHDTV_AC3Support = pHdmi->HDTV_AC3Support;
    OSSemPost(pHdmi->pSem);
#else
    bHDTV_AC3Support = FALSE;
#endif
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return  bHDTV_AC3Support;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_SetAudioMode
 * Description :  This API Set Audio mode of the HDMI device
 * Inputs      :  AudioMode     -> audio mode to be configured
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_HDMI_SetAudioMode(uint8_t audioMode)
{
    HDI_STATUS retval = OK;

#ifdef SHIM_HDMI_SUPPORT
#ifdef  NO_CODE  /*ENABLE_HDMI_AUDIO */
    SHIM_HDMI_t *pHdmi=NULL;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
    pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];
    pHdmi->audioConfig.audioMode = audioMode;
    if(pHdmi->presence == 1)
    {
#ifdef SHIM_STANDBY_HDMI_CLOSE_SUPPORT
        retval = SHIM_HDMI_Configure(pHdmi, FALSE);
#else
        retval = SHIM_HDMI_Configure(pHdmi);
#endif
        if(retval != OK)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_Configure returned %u", retval);
            retval = NOT_OK;
        }
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
#endif
#endif
    return retval;
}


static HDI_STATUS SHIM_HDMISetAspectratio(SHIM_HDMI_t *pHdmi)
{

    HDI_STATUS HdiStatus = OK;
    int iRetVal;
    HDMIAspectRatio hdmi_aspectRatio;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Aspectratio : %s",(pHdmi->aspect_ratio == AR16_9)?"16:9":"4:3");

    /* REVISIT: Now STB middleware taking care of Aspectrato windowing and If it is not taken care, then input Video Aspectio need to be considered */
    hdmi_aspectRatio.pictureAspectRatio = HDMI_SOURCE_ASPECT_RATIO_16_9;
    hdmi_aspectRatio.activeFormatDescriptor = HDMI_AFD_16_9_CENTER;
    hdmi_aspectRatio.topBarEndsLine = 0;
    hdmi_aspectRatio.bottomBarStartsLine = 0;
    hdmi_aspectRatio.leftBarEndsPixel = 0;
    hdmi_aspectRatio.rightBarStartsPixel = 0;
    hdmi_aspectRatio.barinfoValidity = HDMI_BARINFO_INVALID;
    hdmi_aspectRatio.afdValidity = HDMI_AFDINFO_VALID;
    hdmi_aspectRatio.scanInfo = SHIM_HDMI_ASPECT_RATIO_SCAN_INFO;
    hdmi_aspectRatio.scalingInfo = HDMI_SCALING_NO_SCALING;

    if(pHdmi->aspect_ratio == AR16_9)
    {
        hdmi_aspectRatio.pictureAspectRatio = HDMI_SOURCE_ASPECT_RATIO_16_9;
        hdmi_aspectRatio.activeFormatDescriptor = HDMI_AFD_16_9_CENTER;
    }
    else
    {
        hdmi_aspectRatio.pictureAspectRatio = HDMI_SOURCE_ASPECT_RATIO_4_3;
        hdmi_aspectRatio.activeFormatDescriptor = HDMI_AFD_4_3_CENTER;
    }

    iRetVal = HDMI_IOCTL (pHdmi->fd, HDMI_SET_ASPECT_RATIO, &hdmi_aspectRatio);
    if(iRetVal < 0)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_ASPECT_RATIO  ioctl failed, rv = %d, Error message :%s(errno = %d)", iRetVal, strerror(errno),errno);
        HdiStatus = NOT_OK;
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_ASPECT_RATIO sucessful for Aspectratio: %s",(pHdmi->aspect_ratio == AR16_9)?"16:9":"4:3");
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",(HdiStatus == OK)?"SUCCESS":"FAILED");
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_HDMISetTVAspectratio
 * Description :  This API Set Aspect Ratio for the HDMI device
 * Inputs      :  aratio  -> aspect ratio to be configured
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_HDMISetTVAspectratio(ASPECT_RATIOS aratio)
{
    HDI_STATUS HdiStatus= OK;

#ifdef SHIM_HDMI_SUPPORT
    int iRetVal;
    SHIM_HDMI_t *pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    if(pHdmi->presence == true)
    {
        if((pHdmi->hdmi_state == HDMI_AV_RUNNING || pHdmi->hdmi_state == HDMI_READY ) &&
            (pHdmi->hdcp_state != HDCP_AUTHENTICATING))
        {
            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_SET_AVMUTE,NULL);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SET_AVMUTE ioctl failed, Error message :%s(errno = %d)",strerror(errno),errno);
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SET_AVMUTE ioctl SUCCESS");
            }

            /* Set the aspect Ratio for HDMI */
            pHdmi->aspect_ratio = aratio;

            HdiStatus =  SHIM_HDMISetAspectratio(pHdmi);
            if(HdiStatus==OK)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_SetAspectratio success");
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_SetAspectratio failed");
            }

            iRetVal = HDMI_IOCTL(pHdmi->fd,HDMI_CLEAR_AVMUTE,NULL);
            if(iRetVal < 0)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI_CLEAR_AVMUTE ioctl failed, Error message :%s(errno = %d)",strerror(errno),errno);
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI_CLEAR_AVMUTE ioctl SUCCESS");
            }

        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device is not in proper state to configure Aspect ratio hdmi state:%d and hdcp state :%d\n",pHdmi->hdmi_state,pHdmi->hdcp_state );
        }

    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device is not present");
    }
#endif

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",(HdiStatus == OK)?"SUCCESS":"FAILED");
    return HdiStatus;
}


#ifdef SHIM_HDMI_DEVICE_DEBUG
/******************************************************************************
 * Function    :  SHIM_HDMI_Debug
 * Description :  This API display the  avialble HDMI Device Status
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  None
 ******************************************************************************/

void SHIM_HDMI_Debug(void)
{
    uint8_t uiDevCnt;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for(uiDevCnt=0;uiDevCnt < SHIM_HDMI_MAX_DEVICES;uiDevCnt++)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI device %d status :: ",uiDevCnt);
        SHIM_HDMI_Device_Status(&g_Hdmi[uiDevCnt]);
    }
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}

/******************************************************************************
 * Function    :  SHIM_HDMI_DevInit
 * Description :  This API display the specific HDMI Device Instance Status
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  None
 ******************************************************************************/

static void SHIM_HDMI_Device_Status(SHIM_HDMI_t *pHdmi)
{

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device Name           :%s",pHdmi->name);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device video code     :%d",pHdmi->video_code);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device Calorimetry    :%d",pHdmi->colorimetry.colorimetry);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device Pixel Format   :%d",pHdmi->pixelFormat);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI protocol(DVI=1,HDMI=2)    :%d",pHdmi->protocol);

    if(pHdmi->edidRetrieval)
    {
        SHIM_HDMI_EEDID_t TempEEDID_Info;

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device EEDID Retrieval Status :: Retrieved successfully");

        /* Display EEDID register Info */
        TempEEDID_Info = pHdmi->Hdmi_Debug_Info.EEDIDInfo;
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Sink (Monitor) Name:%s", TempEEDID_Info.MonitorName);

        if(TempEEDID_Info.SerialNumber)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Sink (Monitor) Serial Number:%d", TempEEDID_Info.SerialNumber);
        }

        if(TempEEDID_Info.ManufactureWeek && TempEEDID_Info.ManufactureYear)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Manufacture Week/Year :%d/%d", TempEEDID_Info.ManufactureWeek,(SHIM_HDMI_EEDID_MANUFACTURER_YEAR_START+TempEEDID_Info.ManufactureYear));
        }

        if(TempEEDID_Info.Version)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI EEDID Version.Revision: %d.%d", TempEEDID_Info.Version, TempEEDID_Info.Revision);
        }

    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device EEDID Retrieval Staus ::  Failed to Retrieve");
    }
    if(pHdmi->bcapsRetrieval)
    {
        SHIM_HDMI_BCAPS_t TempBCaps_Info;

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device BCaps Retrieval status :: Retrieved successfully");
        /* Display BCaps register Info */
        TempBCaps_Info = pHdmi->Hdmi_Debug_Info.BCapsInfo;

        if(TempBCaps_Info.bFastReAuth)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Supports FAST_REAUTHENTICATION ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST_REAUTHENTICATION not supported");
        }

        if(TempBCaps_Info.bHDCP_1_1)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: HDCP 1.1 Supported");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: HDCP 1.0 Supported");
        }

        if(TempBCaps_Info.bFastTransfer)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST Transfer (400 KHz) supported");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: FAST Transfer (400 KHz) not supported");
        }

        if(TempBCaps_Info.bReadyKSV_FIFO)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Supports READY, KSV FIFO ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: doesn't support READY, KSV FIFO ");
        }

        if(TempBCaps_Info.bHDCPRepeater)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Reciever is Repeater");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BCAPS: Reciever is not Repeater");
        }

        if(TempBCaps_Info.bHDMISupport)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports HDMI PROTOCOL");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDCP Receiver Supports DVI PROTOCOL Only");
        }
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device BCaps Retrieval  status :: Failed to Retrieve");
    }
    if(pHdmi->bstatusRetrieval)
    {
        SHIM_HDMI_BSTATUS_t TempBStatus_Info;

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device BStatus Retrieval status ::  Retrieved successfully");
        /* Display BStatus register Info */

        TempBStatus_Info = pHdmi->Hdmi_Debug_Info.BStatusInfo;

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Attached Down Stream DEVICE_COUNT %u",TempBStatus_Info.Dev_Cnt);

        if(TempBStatus_Info.bMax_Dev_Exceeded)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI BStatus Register:: MAX.Devices Exceeded ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStatus Register:: MAX.Devices not Exceeded ");
        }

        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI Cascade DEVICE depth %u",TempBStatus_Info.CascadeDepth);

        if(TempBStatus_Info.bMax_CascadeExceeded)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI BStatus Register:: MAX. Cascade depth of Repeater Exceeded ");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStatus Register:: MAX. Cascade depth of Repeater not Exceeded ");
        }

        if(TempBStatus_Info.bHDMISupport)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE Supported");
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDMI BStaus Register HDMI_MODE not supported");
        }
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device BStatus Retrieval status ::  Failed to Retrieve");
    }

    /* Display HDMI State History */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device Present State ::  %d",pHdmi->hdmi_state);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI closed state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_CLOSED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_CLOSED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI opened state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_OPENED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_OPENED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Attached state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_ATTACHED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_ATTACHED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Ready state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_READY].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_READY].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI configured state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_CONFIGURED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_CONFIGURED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI AVRunning state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_AV_RUNNING].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[HDMI_AV_RUNNING].ulNSecs);

    /* Display HDMI State History */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Device HDCP Present State ::  %d",pHdmi->hdcp_state);


    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI Non HDCP State timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_NONE].ulSecs,pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_NONE].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Disabled state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_DISABLED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_DISABLED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Authenticating state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_AUTHENTICATING].ulSecs,pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_AUTHENTICATING].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Authenticated state timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_AUTHENTICATED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[HDCP_AUTHENTICATED].ulNSecs);

    /* Display HDMI Events History */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HOT Plug Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HOTPLUG].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HOTPLUG].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HOT UnPlug Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HOTUNPLUG].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HOTUNPLUG].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Authenticated Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_AUTHENTICATED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_AUTHENTICATED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Authenticated Falied Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_AUTHENTICATION_FAILED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_AUTHENTICATION_FAILED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI KSV Revoked Event timestam:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_KSV_REVOKED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_KSV_REVOKED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI KSV Invalid Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_KSV_INVALID].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_KSV_INVALID].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Link Integrity Falied Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_LINK_INTEGRITY_FAILED].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_LINK_INTEGRITY_FAILED].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," HDMI HDCP Link Integrity No Acknowledgement Event timestamp:: %lu secs and %lu nsecs",pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_LINK_INTEGRITY_NOACK].ulSecs,pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[HDMI_HDCP_LINK_INTEGRITY_NOACK].ulNSecs);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}


/******************************************************************************
 * Function    :  SHIM_HDMIParseEedidVesaBlock
 * Description :  This API extract the EEDID VESA block information
 * Inputs      :  pHdmi ->pointer to global HDMI device instance data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_HDMIParseEedidVesaBlock(SHIM_HDMI_t *pHdmi)
{
    HDMIGetEEDIDBlock eedidBlock = {0};
    HDI_STATUS usRetVal=OK;
    unsigned int EEDID_offset = 0, DTD_cnt = 0, DTD_offset =0;  /* Detailed Timing Descriptor(DTD) */
    char SerialNumber_string[20] = {'\0'};
    char VendorID[3]={'\0'};
    char ProductID[3]={'\0'};

    SHIM_HDMI_EEDID_t *pEEDID_Info;

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    pEEDID_Info = &pHdmi->Hdmi_Debug_Info.EEDIDInfo;

    eedidBlock = pHdmi->gEEDID[SHIM_HDMI_EEDID_VESA_BLOCK];


    EEDID_offset = SHIM_HDMI_EEDID_VENDOR_PRODUCT_ID_OFFSET;

    strncpy (VendorID, (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_MANUFACTURER_ID_SIZE);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Manufaturer/Vendor ID String :  %s", VendorID);
    EEDID_offset += SHIM_HDMI_EEDID_MANUFACTURER_ID_SIZE;

    strncpy (ProductID, (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_PRODUCT_ID_SIZE);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Product ID:  %s", ProductID);
    EEDID_offset += SHIM_HDMI_EEDID_PRODUCT_ID_SIZE;

    strncpy ((char *)(&pEEDID_Info->SerialNumber), (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_SERIAL_ID_SIZE);
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Serial ID:  %lu",pEEDID_Info->SerialNumber);
    EEDID_offset += SHIM_HDMI_EEDID_SERIAL_ID_SIZE;

    if((eedidBlock.eedid[EEDID_offset] >=1) && (eedidBlock.eedid[EEDID_offset] <=54))
    {
        strncpy ((char *)(&pEEDID_Info->ManufactureWeek), (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_MANUFACTURER_WEEK_SIZE);
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Week of Manufature:  %d", pEEDID_Info->ManufactureWeek);
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Week of Manufature");
    }

    EEDID_offset +=SHIM_HDMI_EEDID_MANUFACTURER_WEEK_SIZE;

    if(eedidBlock.eedid[EEDID_offset] > 3)
    {
        /* SHIM_HDMI_EEDID_MANUFACTURER_YEAR_SIZE   (1) */
        strncpy ((char *)(&pEEDID_Info->ManufactureYear), (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_MANUFACTURER_YEAR_SIZE);
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," YEAR of Manufature:  %d", (SHIM_HDMI_EEDID_MANUFACTURER_YEAR_START+pEEDID_Info->ManufactureYear));
    }
    else
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Year and Manufatured before EDID standard was defined");
    }

    EEDID_offset +=SHIM_HDMI_EEDID_MANUFACTURER_YEAR_SIZE;

    strncpy ((char *)(&pEEDID_Info->Version), (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_VERSION_SIZE);
    EEDID_offset +=SHIM_HDMI_EEDID_VERSION_SIZE;

    strncpy ((char *)(&pEEDID_Info->Revision), (char *)&(eedidBlock.eedid[EEDID_offset]),SHIM_HDMI_EEDID_REVISION_SIZE);

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," EEDID Version and Revision:  %d.%d",pEEDID_Info->Version, pEEDID_Info->Revision);

    memset (pEEDID_Info->MonitorName, '\0',sizeof(pEEDID_Info->MonitorName));

    /* Parsing  Detailed Timing Descriptor(DTD) blocks*/
    for(DTD_cnt = 0; DTD_cnt < SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCKS; DTD_cnt++)
    {
        /* Addressing detailed descriptor block */
        DTD_offset = SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCK_START_OFFSET + (DTD_cnt * SHIM_HDMI_EEDID_DETAILED_TIMING_BLOCK_SIZE);

        /* Check whether detailed timing block is in descriptor mode */
        if ((eedidBlock.eedid[DTD_offset] == 0x00) && (eedidBlock.eedid[DTD_offset+1] == 0x00) && (eedidBlock.eedid[DTD_offset+2] == 0x00))
        {


            /* Check  Monitor Serial number descriptor has provided or not */
            if ((eedidBlock.eedid[DTD_offset+3] == 0xFF) && (eedidBlock.eedid[DTD_offset+4] == 0x00))
            {
                memset (SerialNumber_string, '\0', sizeof(SerialNumber_string));
                strncpy (SerialNumber_string, (char *)&(eedidBlock.eedid[DTD_offset+5]), SHIM_HDMI_EEDID_MONITOR_NAME_STRING_SIZE);
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Monitor Serial Number:  %x serialnumber length :%d", SerialNumber_string,strlen(SerialNumber_string));
            }

            /* Check whether It has provided Monitor name descriptor */
            if (((eedidBlock.eedid[DTD_offset+3] == 0xFC) || (eedidBlock.eedid[DTD_offset+3] == 0xFE)) && (eedidBlock.eedid[DTD_offset+4] == 0x00))
            {
                strncpy (pEEDID_Info->MonitorName, (char *)&(eedidBlock.eedid[DTD_offset+5]), SHIM_HDMI_EEDID_MONITOR_NAME_STRING_SIZE);
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Monitor Name:  %s", pEEDID_Info->MonitorName);
            }

        }
    }

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status =%u",usRetVal);
    return usRetVal;

}

#endif


/******************************************************************************
 * Function    :  HDIConfigureHDMIVsi
 * Description :  This API is used to configure VSI Infoframes for 3D signalling
 * Inputs      :  decoder     -> Decoder Information
 *                vsi_config_p        -> Vendor specific Information structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 *      PORT_ERROR if HDMI port is not reserved
 *      FEATURE_NOT_SUPPORTED if 3D feature is not supported
 *      PARAMETER_ERROR for invalid parameter
 *      HARDWARE_RESTRICTION if none of the specified configuration is supported
 ******************************************************************************/


HDI_STATUS HDIConfigureHDMIVsi (DEVICE_NO decoder,HDI_HDMI_VSI_CONFIG *vsi_config_p)
{

    HDI_STATUS status=OK;
#if defined SHIM_STEREOSCOPIC_3D_SUPPORT && defined SHIM_HDMI_SUPPORT
    UBYTE os_err;
    SHIM_HDMI_t *pHdmi;
    pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];

    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"decoder=%d, vsi_config_p : %p",decoder,vsi_config_p);
    OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
    if(os_err!=OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
        status=NOT_OK;
        return status;
    }

    status = SHIM_ConfigureVSI(pHdmi,vsi_config_p);

    os_err=(UBYTE)OSSemPost(pHdmi->pSem);
    if(os_err != OS_NO_ERR)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI OSSemPost returned failure %d",os_err);
        status = NOT_OK;
    }
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_STEREOSCOPIC_3D_SUPPORT not defined!!");
    status=FEATURE_NOT_SUPPORTED;
#endif /*SHIM_STEREOSCOPIC_3D_SUPPORT && SHIM_HDMI_SUPPORT*/
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status =%u",status);
    return status;

}

/******************************************************************************
 * Function    :  HDISetHDMISpd
 * Description :  This API is used to send SPD infoframes
 * Inputs      :  decoder     -> Decoder Information
 *                hdmi_spd_info_p      -> SPD structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 *      PORT_ERROR if HDMI port is not reserved
 *      PARAMETER_ERROR for invalid parameter
 *      FEATURE_NOT_SUPPORTED if driver does not have the capability to transmit SPD infoframes
 ******************************************************************************/
HDI_STATUS HDISetHDMISpd (DEVICE_NO decoder,HDI_HDMI_SPD_INFO *hdmi_spd_info_p)
{
    HDI_STATUS status=OK;
#ifdef SHIM_HDMI_SUPPORT
    int rv;
    UBYTE os_err;
    SHIM_HDMI_t *pHdmi;
    HDMISPDInfoframe *hdmi_spdInfoFrame=NULL;/*SPD infoframe to be configured*/
    pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];
    do
    {
        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            status=NOT_OK;
            break;
        }
        if(hdmi_spd_info_p == NULL)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameters");
            status=PARAMETER_ERROR;
            break;

        }
        HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,
            "decoder=%d, vendor name=%s, product description=%s, source device type=%d",
            decoder,hdmi_spd_info_p->vendor_name,hdmi_spd_info_p->product_description,
            hdmi_spd_info_p->source_info);



        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(HDMI)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI Port is not reserved");
            status = PORT_ERROR;
            break;

        }
        if(pHdmi->protocol!=HDMI_PROTOCOL_HDMI)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"device not running with HDMI protocol");
            status=NOT_OK;
            break;

        }
        if(pHdmi->caps.version>=HDMI_CAP_V1 && pHdmi->features&HDMI_FEATURE_INFOFRAME_SPD)
        {
            hdmi_spdInfoFrame=(HDMISPDInfoframe *)SHIM_HDMI_MALLOC(sizeof(HDMISPDInfoframe));

            if(hdmi_spdInfoFrame == NULL)
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed for hdmi_spdInfoFrame ");
                status = NOT_OK;
                break;
            }

            /*updating the SPD infoframe parameters */
            memcpy(hdmi_spdInfoFrame->vendorName,hdmi_spd_info_p->vendor_name,sizeof(hdmi_spd_info_p->vendor_name));
            memcpy(hdmi_spdInfoFrame->productDescription,hdmi_spd_info_p->product_description,sizeof(hdmi_spd_info_p->product_description));
            hdmi_spdInfoFrame->sourceDeviceType=hdmi_spd_info_p->source_info;

            if(pHdmi->hdmi_state == HDMI_READY)
            {
                rv=HDMI_IOCTL(pHdmi->fd,HDMI_SET_SPD_INFOFRAME,hdmi_spdInfoFrame);
                if(rv<0)
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL HDMI_SET_SPD_INFOFRAME failed with retval=%d,errno=%d",rv,errno);
                    status=NOT_OK;
                }
                else
                {
                    HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IOCTL HDMI_SET_SPD_INFOFRAME successful");
                }
            }
            else
            {
                HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI not in HDMI_READY state thus not transmitting SPD infoframes, present state=%d",pHdmi->hdmi_state);
                status=NOT_OK;
            }
            free(hdmi_spdInfoFrame);
        }
        else
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"driver does not have the capability to transmit SPD infoframes");
            status=FEATURE_NOT_SUPPORTED;
        }
    }while(0);

    /* release the semaphore only if sempend is succesful */
    if(os_err == OS_NO_ERR)
    {
        os_err=(UBYTE)OSSemPost(pHdmi->pSem);
        if(os_err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI OSSemPost returned failure %d",os_err);
            status = NOT_OK;
        }
    }
#else
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_HDMI_SUPPORT not defined!!");
    status=FEATURE_NOT_SUPPORTED;
#endif /*SHIM_STEREOSCOPIC_3D_SUPPORT && SHIM_HDMI_SUPPORT*/
    HDMI_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status =%u",status);
     /*end of do-while*/
    return status;
}



HDI_STATUS HDISHIM_GetHDMIOutputDiag(DEVICE_NO decoder, HDI_SHIM_HDMI_DIAG *diag)
{
    HDI_STATUS usRetVal = NOT_OK;

#if defined(SHIM_HDMI_SUPPORT)

    SHIM_HDMI_t *pHdmi=NULL;
    UBYTE err = OS_SEM_ERR;

    do
    {
        /* REVISIT -> HDMI device Instance has to be provided to support multiple HDMI devices -MSRAM*/
        pHdmi = &g_Hdmi[SHIM_HDMI_DEVICE_0];

        if (NULL == diag)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error incorrect port");
            usRetVal = PARAMETER_ERROR;
            break;
        }

        OSSemPend(pHdmi->pSem,OS_NO_TIMEOUT,&err);
        if(err != OS_NO_ERR)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
            usRetVal=NOT_OK;
            break;
        }

        if(!(SHIM_AV_Get_Port_Reserve_Status(HDMI)))
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Port is not reserved");
            usRetVal = PORT_ERROR;
            break;
        }
        else if(pHdmi->presence!= true)
        {
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI is not present");
            usRetVal = HARDWARE_RESTRICTION;
            break;
        }

        if (diag->num_drv > HD_VID_CODE_MAX)
        {
            diag->num_drv = HD_VID_CODE_MAX;
        }

        if (diag->num_tv > HD_VID_CODE_MAX)
        {
            diag->num_tv = HD_VID_CODE_MAX;
        }

        memcpy(diag->drv, pHdmi->drv_pixelformats, (diag->num_drv * sizeof(HDISHIM_HDMI_PixelFormats)));
        memcpy(diag->tv, pHdmi->eedid_vic, (diag->num_tv * sizeof(HDISHIM_HDMI_PixelFormats)));

        diag->video_code        = pHdmi->video_code;
        diag->ext_video_code    = pHdmi->ExtVideoCode;
        diag->eedid_preference  = pHdmi->eedid_preference;
        diag->edid_retrieval    = pHdmi->edidRetrieval;
        diag->hdmi_version      = pHdmi->hdmi_version;
        diag->hdcp_version      = pHdmi->hdcp_version;
        diag->hdcp_version_tv   = pHdmi->hdcp_version_tv;
        memcpy(diag->hdcp_protocol_list_mw, pHdmi->hdcp_protocol_list_mw, sizeof(diag->hdcp_protocol_list_mw));
        diag->curr_hdcp_protocol    = pHdmi->curr_hdcp_protocol;
        diag->pixel_format          = CDI_TO_SHIM_PIXEL_FORMAT(pHdmi->pixelFormat);
        diag->colour_depth          = CDI_TO_SHIM_COLOR_DEPTH(pHdmi->colourDepth);
        diag->hdcp_enabled          = pHdmi->hdcpEnabled;
        diag->hdcp_requested        = pHdmi->hdcp_requested;
        diag->hdcp_failed           = pHdmi->hdcp_failed;
        diag->hdcp_encrypted        = (pHdmi->hdcp_encryption == HDCP_ENCRYPTION_ENABLED);

        usRetVal = OK;

    }while(0);

    if(err==OS_NO_ERR)
    {
        OSSemPost(pHdmi->pSem);
    }
#endif

    return usRetVal;
}

#ifdef SHIM_HDMI_CEC_SUPPORT
int cecWriteIoctl(HDMICECMessage *hdmi_cec_message)
{
    int rv = NOT_OK;
    SHIM_HDMI_t *pHdmi=&g_Hdmi[SHIM_HDMI_DEVICE_0];
#ifdef SHIM_HDMI_CEC_DIAGNOSTICS
    int cec_write_error = 0;
    uint8_t opcode = 0;
#endif /* SHIM_HDMI_CEC_DIAGNOSTICS */

    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
#ifdef HDMI_FEATURE_EXTENDED_CEC
    if((pHdmi->features & HDMI_FEATURE_EXTENDED_CEC)!=0)
    {
        rv = ioctl(pHdmi->fd, HDMI_CEC_WRITE_EX, hdmi_cec_message);
        if(rv < 0)
        {
#ifdef SHIM_HDMI_CEC_DIAGNOSTICS
            /* Store only write errors */
            cec_write_error = errno;
            opcode = hdmi_cec_message->message[0];

            /* Call function to store result (failure) in global variable based on opcode */
            SHIM_hdmiCEC_StoreDiagInfo(opcode, cec_write_error);
#endif /* SHIM_HDMI_CEC_DIAGNOSTICS */
            HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                " HDMI_CEC_WRITE_EX failed ");
        }
    }
#elif defined(HDMI_FEATURE_CEC)
    if((pHdmi->features & HDMI_FEATURE_CEC)!=0)
    {
        rv = ioctl(pHdmi->fd, HDMI_CEC_WRITE, hdmi_cec_message);
    }
#endif /*HDMI_FEATURE_EXTENDED_CEC*/
    HDMI_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return rv;
}
#endif /* SHIM_HDMI_CEC_SUPPORT */

/* Function to get the HDMI CEC diagnostic information
 * Output parameter: p_diag_info must be non-NULL
 * Returns: OK on success, PARAMETER_ERROR if parameter is NULL, NOT_OK if CEC diagnostics not supported */
HDI_STATUS HDISHIM_GetHDMICecDiagInfo(HDMI_CEC_DIAG_INFO* p_diag_info)
{
    HDI_STATUS usRetVal = NOT_OK;
#if defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS)
    /* Validate that the output parameter is provided */
    if(p_diag_info == NULL)
    {
        HDMI_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter: Output parameter must not be NULL");
        usRetVal = PARAMETER_ERROR;
    }
    else
    {
        /* Retrieve CEC diagnostic information */
        p_diag_info->cec_opcode = (ULONG)g_hdmi_cec_diag_info.cec_diag_opcode;
        p_diag_info->cec_write_error_status = (ULONG)g_hdmi_cec_diag_info.cec_diag_write_status;
        usRetVal = OK;
    }
#endif /* defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS) */
    return usRetVal;
}
