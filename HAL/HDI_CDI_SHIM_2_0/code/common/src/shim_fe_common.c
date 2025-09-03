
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
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  hdifront_common.c
 *  Author              :  Vijay Chundury
 *  Originated          :  5/1/5
 *
 *  Description         :  Header file for HDI sat frontend driver
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author: ravis       $$Date:   Jul 24 2006 14:13:56  $
 *  $Revision:   1.1  $$Author: sridharg    $$Date:   Sep 11 2008 12:12:00  $
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621490 -USB ethernet Network device support modifications
CQ=>ULive00621500 -IP FrontEnd modifications
CQ=>ULive00654632 - Shim 1.0 Changes related to satellite front end needs to be ported to Shim 2.0 - v1.18
CQ=>ULive00688926 - CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode v1.42
CQ=>ULive00688926 - CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode v1.43
CQ=>ILive00762234 - During the first time installation of Sky Mexico, the application crashes with bus error. - v1.48
CQ=>ULive00688926 - CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode  v1.50
CQ=>ULive00767647 - [SHIM2.0]:During SAT CR Installation signal strength and power seen for only one tuner and its NOT Locking - v1.51
CQ=>ULive00770980-[GET LIVE][ON]Signal not recovered on connecting RF back. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00875069-Enhance the FEATURE_CONFIG_SIGNAL_SYMMETRY support in SHIM2.0  v1.86
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00877590=>Implementing the NonTS playback related changes v1.89
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive00957862 - NDS:STRESS:STB crash observed on running the overnight stress -1SR in back ground +My archive +play recorded content+trick modes v2.11
CQ=>ULive01103343 - Klocworks Warnings to be removed 2.23
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01121654 - Implementation of DVB-T2 feature in SHIM v2.83, v2.87
CQ=>ULive01278308 - Tuner Device enhancement for CDI issue 18 v2.89
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01278308 - Tuner Device enhancement for CDI issue 18 v2.95
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.08_CI_237,v3.11_CI_240,v3.13_CI_242
CQ=>ULive01272178 - Implementation of ISDB-T feature in SHIM, vCI_250
CQ=>ULive01467873 - tuning failed for terrestrial channels in CJH v3.28_CI_260
CQ=>ULive01470999 - [IP][MF]:STB hangs on running the channel Zap continuously with 5 seconds delay - v3.37_CI_269, CI_270
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removal)
CQ=>ULive01476542 - SHIM2.0 changes to support OTT VOD Playback - CI_314
CQ=>ULive01506916- SatCR – ‘No signal’ on channel zap in SatCR collision CI_317
CQ=>ULive01736267 - Not locked status update to tuner to notify fresh tune request CI_0364
CQ=>ULive01739425-Removing the dependency of a macro to support CDI Issue 18 CI_369
CQ=>ULive01739822 - reset LNB when switching from single inlet RF mode(loop through) to normal mode without rebooting  (clone:ULive01736500) - CI_370
CQ=>ULive01748731-Update new HDI interfaces for CNR based signal quality support CI_381
CQ=>ULive01749521 - signal not locking due to tuner ioctl returns improper value as per CDI CI_383
CQ=>ULive01486621-Initial changes to support for NSR support CI_403
CQ=>ULive01925633- Implementation of  HDIGetRfSignalStrengthCapXt function call CI-416
CQ=>ULive01931180 - Addition of validation check in the newly added function HDIGetRfSignalStrengthCapXt() CI_421
CQ=>ULive01919063 - Changes for nSR feature for cable and terrestrial CI_437
CQ=> ULive01943783 - Resolve the SHIM warnings - CI_441
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479, Removed warnings CI_480
CQ=>ULive02219895 - Deprecation of few API's to support changes for nSR CI_490,CI_491,CI_492, CI_493
CQ=>ULive02244584 - Changes for assigning device number for nSR.CI_508
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_510
CQ=>ULive02244982 - Genie Tool Support: Front End Support (CABLE & TERRESTRIAL) CI_515
CQ=>ULive02317779 - Returning the correct device number for IP Frontend. CI_525
CQ=>ULive02331417 - Logical device number updation for nSR changes for USB Tuner CI_528
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up
CQ=>ULive02374399 - [Automation- DTT] Popup for informing the 'DTT tuner is detected' is not displaying while connection the DTT tuner.  CI_553
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
*/

#include "shim_fe_inc.h"
#include "shim_ip_fe.h"
#include "shim_satellite_fe_inc.h" /* consider the hierarchy of inclusion of header files : Revisit */
#include "shim_proc_hndlr.h"
#include "shim_cable_fe_inc.h"
#include "shim_terrestrial_fe_inc.h"
#include "hx_vcr.h"
#include "hdievent.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif
#include "hdishim_pvr.h"

#include "hdishim_demux.h"
#include "hdishim_common.h"

#ifdef SHIM_CONFIG_ABS_SUPPORT
#include "sarfttunerabss.h"
#endif /* SHIM_CONFIG_ABS_SUPPORT */

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(TUNER_SHIM)
XDEBUG_DEFINE_FILE("shim_fe_common.c", TUNER_SHIM)
static const char *shim_ver = "TUNER_SHIM 2.0";
SHIM_XDebugLog(tuner,TUNER_SHIM)
#endif

#define MIN_OF_THREE(a, b, c) ((a<b)? ((a<c) ? a:c): ((b<c) ? b:c))
#define ZERO_SIGNAL_STRENGTH_ON_NOLOCK

#define ACTIVATE_MULTI_MODE_TUNER        "ACTIVEFE_FE" /* for switching to cable in dual mode tuner */
#define DEACTIVATE_MULTI_MODE_TUNER    "DEACTIVEFE_FE" /* for stop polling for the current cable frontend of the dual mode tuner */
#define INVALID_TUNER_MODE 0                           /* for Invalid tuner mode  */

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
unsigned long gTotalSatTuners =0;
unsigned long gTotalCableTuners =0;
unsigned long gTotalTerrestrialTuners=0;
unsigned long gTotalTuners=0;
unsigned long gTotalHwTuners=0;

static XCONNECTION  dummy_xcon_array[256] = { 0 };

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
TYPE_MAP typeMap[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#else
SHIM_RF_FRONTEND gTunerInfo[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#if defined(SAT_FRONTEND_SUPPORTED) || defined(CABLE_FRONTEND_SUPPORTED) || defined(TERRESTRIAL_FRONTEND_SUPPORTED)
static ULONG   TaskFeStack[HYBRID_FE_PRIORITY/4];
#endif

#ifdef SHIM_CONFIG_LNB_OVERCURRENT
static ULONG LNBTaskStack[SAT_FE_STACK_SIZE/ 4];
#endif

#ifdef SAT_FRONTEND_SUPPORTED
extern BOOLEAN g_SHIM_IsLNBInitialized;
OS_EVENT *g_SHIM_tuner_sync_sem = NULL;
extern SHIM_SATELLITE_FE_STATUS gSATFE;
#endif
OS_EVENT *g_SHIM_tuner_sem = NULL;

extern bool isgenie;

#ifdef SHIM_GENIE_TOOL_SUPPORT
extern bool isgenie_RF_CONNECT;
#endif

extern BOOLEAN IsBoxWakupFromPstandbySuspend;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
 extern OS_EVENT *power_sem;
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
OS_EVENT *g_SHIM_multi_mode_tuner_sync_sem = NULL;

#ifdef CABLE_FRONTEND_SUPPORTED
SHIM_CABLE_FE_STATUS  gCABLEFE[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#endif

#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
SHIM_TERRESTRIAL_FE_STATUS gTERRFE[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#endif

#if defined(TERRESTRIAL_FRONTEND_SUPPORTED) || defined(SAT_FRONTEND_SUPPORTED)
int notifyFD[2]; /* pipe for notifying the Hybrid task */
#endif


HDI_STATUS SHIMDeactivateRfFrontEndXt(XCONNECTION xconnection,
        RF_FRONT_ENDS front_end,
        DEVICE_NO device_no);

HDI_STATUS SHIM_FreeTunerMapBySlot ( int slot );


XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,
                                                                                  DEVICE_NO prod_device,
                                                                                  XCONNECTION xconnection );

int SHIM_GetFDByMapSlot ( int slot );
int SHIM_GetFDByXconnNum ( XCONNECTION xconn,BOOLEAN IsDummy );
int SHIM_FirstGetXconnByFD ( int  fd,BOOLEAN IsDummy );

#ifdef SAT_FRONTEND_SUPPORTED
int SHIM_GetSatFESlotBydevname ( char *devicename );
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
HDI_STATUS SHIM_FreeTerrFEBySlot ( int slot );
int SHIM_GetTerrFESlotBydevname ( char *devicename );
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
int SHIM_GetCableFESlotBydevname ( char *devicename );
extern int SHIMCdi2hdi_mod_conversion(int modulation);
#endif /* CABLE_FRONTEND_SUPPORTED */

OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size);

int gtunerReadFifoFd; /* Read fd of the FIFO for notifying the Hybrid task */
int gtunerWriteFifoFd; /* Write fd of the FIFO for notifying the Hybrid task */

#if defined (CABLE_FRONTEND_SUPPORTED) || defined(TERRESTRIAL_FRONTEND_SUPPORTED)
#define DEFAULT_STABLE_LOCK_PERIOD        10
#define DEFAULT_NO_LOCK_TIMEOUT_PERIOD   2000
unsigned long uiTunerNoLockTimeOut;
unsigned long uiTunerStableLockPeriod;
#endif /* CABLE_FRONTEND_SUPPORTED || TERRESTRIAL_FRONTEND_SUPPORTED */

#if ((defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)) && defined(IP_FRONTEND_SUPPORTED))
#define MAX_NO_MEMORYFRONTEND_DEVICES  (SHIM_MAX_IP_FRONT_ENDS + 1)
#elif (defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK))
#define MAX_NO_MEMORYFRONTEND_DEVICES 1
#elif defined(IP_FRONTEND_SUPPORTED)
#define MAX_NO_MEMORYFRONTEND_DEVICES SHIM_MAX_IP_FRONT_ENDS
#endif/*defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)*/

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  inline keywoord is included in definition of PARSER_GEN_ReadChar function, so it is giving linker errors
  For resolving these linker errors added static keyword prefix to inline at function declaration.*/
static inline void SHIM_IsMultiModeTuner( bool *pisMultiModeTunerPresent );
int SHIM_GetTypeMapSlotBydevname ( char *devicename );

#if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION)
void   IPFrontEndTask(void *pData);
static ULONG TaskIPFeStack[IP_FE_STACK_SIZE / 4];
#endif /* IP_FRONTEND_SUPPORTED || ETH_STATUS_NOTIFICATION */


XCONNECTION SHIM_GetFreeDummyXconnetion (void );
XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,DEVICE_NO prod_device,XCONNECTION xconnection );
XCONNECTION SHIM_GetOrgXconnByDummyXconn(XCONNECTION xcon);
void SHIM_FreeDummyXconnection(XCONNECTION dummy_xconnection);

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices);
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK))*/

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
extern MemoryFrontEndDevice MemoryFEDevice[SHIM_MAX_MEMORY_FRONT_ENDS];
void SHIMInitializeMemoryFe(void);
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */

#ifdef SAT_FRONTEND_SUPPORTED
int  SHIM_GetFreeSatFESlot ( char *devicename );
HDI_STATUS SHIMAttachLNBInNormalMode(void);

void SHIMInitializeSatFe(int device, int frontEndFD, unsigned int modes,int satslot,char *devicename,BOOLEAN bIsUSBType );
HDI_STATUS SHIMConfigureSatFe(void);
extern void SHIMInitializeLNBDevices(void);
extern HDI_STATUS SHIMLNBConfigureDefaultValues(int lnb_index, int tuner_device_no);
void SatFrontEndHandle(struct pollfd *pollfds, int pollval, int *satPollTimeOut);
void satellite_tuner_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
#endif

#ifdef CABLE_FRONTEND_SUPPORTED
void SHIMInitializeCableFe(int device,int frontEndFD, uint32_t modes,int cableslot,char *devname,BOOLEAN bIsUSBType);
HDI_STATUS SHIMConfigureCableFe(void);
void cable_tuner_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
void CableFrontEndHandle(struct pollfd *pollfds, int pollval, int *cablePollTimeOut, int numCablePollFds);
#endif

#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
void TerrFrontEndHandle(struct pollfd *pollfds, int pollval, int *terrPollTimeOut, bool taskWakenUp);
void SHIMInitializeTerrestrialFe(int device,int frontEndFD, uint32_t modes,int Terrslot,char *devname,BOOLEAN bIsUSBType);
HDI_STATUS SHIMConfigureTerrFe(void);
int  SHIM_GetFreeTunermapSlot ( char *devicename );
int  SHIM_GetFreeTerrFESlot ( char *devicename );
#endif

#ifdef CABLE_FRONTEND_SUPPORTED
int  SHIM_GetFreeCableFESlot ( char *devicename );
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef ETH_STATUS_NOTIFICATION
HDI_STATUS EtherInit(void);
#endif

BOOLEAN SHIM_MapTunerInfo ( int frontEndFD, uint32_t modes,int device_no,
                                                        int  typemapslot,char *devname,BOOLEAN bIsUSBType );

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
void getTypeByIndex(int fe_index, int *typeIndex, FRONTEND_TYPE *type);
void getTypeByFD(int fd, int *typeIndex, FRONTEND_TYPE *type);
#else
void getTypeByIndex(int fe_index, int *typeIndex, FRONTEND_TYPE_EX *type);
void getTypeByFD(int fd, int *typeIndex, FRONTEND_TYPE_EX *type);
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

void CreateHybridFrontEndTask(void *pdata);
HDI_STATUS FrontEndInit(void);
int H2CFE_NumFrontEnds(RF_FRONT_ENDS frontend_type);

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
HDI_STATUS SHIM_GetRfCNR(RF_FRONT_ENDS front_end, DEVICE_NO device_no, USHORT *CNR );
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

#if defined(CABLE_FRONTEND_SUPPORTED) || defined(TERRESTRIAL_FRONTEND_SUPPORTED)
extern HDI_STATUS GetTunerStableLockPeriod(unsigned long *value);
extern HDI_STATUS GetTunerNoLockTimeOut(unsigned long *value);
#endif

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
HDI_STATUS SHIMCloseTunerDevice(void);
#endif

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING


int SHIM_GetRfDeviceNum(DEVICE_NO dev_no,RF_FRONT_ENDS fe_type);
int SHIM_GetNumCaps(int modes);
int SHIM_GetTunerIndex(SHORT tun_idx, RF_FRONT_ENDS fe_type);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
UBYTE  SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_TYPE frontendType);
#else  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
UBYTE SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_TYPE_EX frontendType);
#endif     /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif

static int  OpenFifo( char *filename,int *read_fd, int *write_fd);

#ifdef SHIM_CONFIG_LNB_OVERCURRENT
void LNBDeviceTask(void *pdata);
#endif


/******************************************************************************
 * Function:      OpenFifo()
 * Inputs:        filename,read_fd,write_fd
 * Ouputs:        read_fd, write_fd
 * Returns:       error value in int
 * Description:   Create a FIFO with specified file name and also create FDs for read & write operation.
 ******************************************************************************/
int  OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int rv=-1;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "Entering OpenFifo function");

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "filename = %s", filename);
    rv = mkfifo((char *)filename, S_IRWXU);
    if(rv<0)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tuner mkfifo returned error %d, filename:%s",errno, filename);
            return (rv);
    }

    *read_fd    = open((char*)filename, O_NONBLOCK|O_RDONLY);

    if (*read_fd < 0)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tuner fifo-read_fd open returned error %d, filename:%s",errno, filename);
        return (rv);
    }

    *write_fd   = open((char*)filename, O_WRONLY);

    if (*write_fd < 0)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tuner fifo-write_fd open returned error %d, filename:%s",errno, filename);
        return (rv);
    }

    unlink((char*)filename);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT, "Status  :%d",rv);
    return (rv);
}
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
int SHIM_GetNumCaps(int modes)
{

        int count=0;
        int sat_count=0;
        int cable_count=0;
        int terr_count=0;
TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY, "modes is 0x%x",modes);
        while(modes)
        {
            switch(modes & (~(modes-1)))
            {
#ifdef SAT_FRONTEND_SUPPORTED
              case TUNER_MODE_SAT_DVB_S:
                    sat_count++;
               break;
               case TUNER_MODE_SAT_DVB_S2:
                    sat_count++;
               break;

#endif
#ifdef CABLE_FRONTEND_SUPPORTED
                case TUNER_MODE_CAB_ANNEX_A:
                     cable_count++;
                     break;
                case TUNER_MODE_CAB_ANNEX_B:
                     cable_count++;
                     break;
                case TUNER_MODE_CAB_ANNEX_C:
                     cable_count++;
                     break;
                case TUNER_MODE_CAB_ANNEX_D:
                     cable_count++;
                     break;

#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
                    terr_count++;
                    break;
#endif
                case TUNER_MODE_TER_DVB_T:
                    terr_count++;
                    break;
                case TUNER_MODE_TER_ATSC:
                    terr_count++;
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
                    terr_count++;
                    break;

#endif
#endif
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown mode 0x%x",modes);
                        break;
             }
            modes = modes&(modes-1);
          }
        count=sat_count+ cable_count+terr_count;
TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT, "Count  :%d",count);
        return count;
}
int SHIM_GetRfDeviceNum(DEVICE_NO dev_no,RF_FRONT_ENDS fe_type)
{
    int retval=dev_no;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
        switch(fe_type)
        {
            case SATELLITE:
              retval = gTunerInfo[dev_no].satFeIndex;
             break;
              case CABLE:
                retval = gTunerInfo[dev_no].cableFeIndex;
             break;
                case TERRESTRIAL:
                retval = gTunerInfo[dev_no].TerrFeIndex;
                break;
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		case MEMORY:
		retval = dev_no;
		break;
#endif
            default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"NO MATCH FOR THE MODE");
            break;
         }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"retval is %d",retval);
    return (retval);
}

int SHIM_GetTunerIndex(SHORT tun_idx, RF_FRONT_ENDS fe_type)
{
    int dev_no=0;
    int retval=-1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for (dev_no = 0; dev_no < SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; dev_no++)
   {
        switch(fe_type)
        {
            case SATELLITE:
                if (gTunerInfo[dev_no].satFeIndex == tun_idx )
                {
                    retval = dev_no;
                }
             break;
              case CABLE:
                if (gTunerInfo[dev_no].cableFeIndex == tun_idx )
                {
                    retval = dev_no;
                }
             break;
               case TERRESTRIAL:
                 if (gTunerInfo[dev_no].TerrFeIndex == tun_idx )
               {
                    retval = dev_no;
                }
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		case MEMORY:
		retval = dev_no;
		break;
#endif
              break;
            default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NO MATCH FOR THE INDEX invalid fe_type =%d",fe_type);
            break;
         }
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"SHIM_GetTunerIndex : dev_no is %d",retval);
    return (retval);
}

#endif

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
void SHIMInitializeMemoryFe(void)
{

    int xconnection_index =0;
    int fe_index = 0;

   for (fe_index = 0; fe_index < SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES; fe_index++)
   {
          MemoryFEDevice[fe_index].in_use = FALSE;
          MemoryFEDevice[fe_index].num_shares = 0;
          MemoryFEDevice[fe_index].dummy_xconnection = 0;

         for(xconnection_index = 0 ;xconnection_index < MAX_TUNER_XCONNECTIONS ; xconnection_index++)
         {
             MemoryFEDevice[fe_index].xconnection[xconnection_index] = XCONNECTION_INVALID;
         }

   }

}
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */
#ifdef SAT_FRONTEND_SUPPORTED
/******************************************************************************
 * Function:      SHIMInitializeSatFe()
 * Inputs:        device number, fd, mode
 * Ouputs:        None
 * Returns:       None
 * Description:   Initializes the satellite structure with corresponding values.
 ******************************************************************************/
void SHIMInitializeSatFe(int device, int frontEndFD, unsigned int modes,int satslot,char *devicename,BOOLEAN bIsUSBType )
{
    int xconnection_index =0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"device = %d, fd = %d, mode = %d devicename:%s",device,frontEndFD,modes,devicename);

    /* Initialize the Satellite front-end structure with default values */
    gSATFE.TunerDevice[satslot].fd = frontEndFD;
    gSATFE.TunerDevice[satslot].in_use = FALSE;
    gSATFE.TunerDevice[satslot].lock_requested = FALSE;
    gSATFE.TunerDevice[satslot].lock_status = SAT_FRONT_END_NOT_LOCKED;
    gSATFE.TunerDevice[satslot].ConfiguredMode = 0;
    gSATFE.TunerDevice[satslot].num_shares = 0;
    gSATFE.TunerDevice[satslot].mode =0;
    gSATFE.TunerDevice[satslot].lnb_connection_id = -1;
    gSATFE.TunerDevice[satslot].tuner_connections=NULL;
    gSATFE.TunerDevice[satslot].bIsPluggable = bIsUSBType;
    gSATFE.TunerDevice[satslot].IsInserted      = TRUE;


    /*Only copy the devicename for the first time*/
    strcpy(gSATFE.TunerDevice[satslot].devicename,devicename);

    if ( NULL == gSATFE.TunerDevice[satslot].sat_fe_sem )
    {
        gSATFE.TunerDevice[satslot].sat_fe_sem = OSSemCreate(1);

        if(gSATFE.TunerDevice[satslot].sat_fe_sem ==NULL)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for SAT tuner");
            return;
        }
    }

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    memset(&gSATFE.TunerDevice[satslot].tunerCnrCaps,
                    0,
                    sizeof(gSATFE.TunerDevice[satslot].tunerCnrCaps));
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    for( xconnection_index =0;xconnection_index < MAX_TUNER_XCONNECTIONS ; xconnection_index++)
    {
        gSATFE.TunerDevice[satslot].xconnection[xconnection_index] = XCONNECTION_INVALID;
    }

    /* Check if the tuner is supporting DVB-S2 or DVBS mode */
    if (modes & TUNER_MODE_SAT_DVB_S2)
    {
        gSATFE.TunerDevice[satslot].mode = modes;
        gSATFE.TunerDevice[satslot].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVB-S2 tuner",TUNER_DEVICE_NAME,satslot);
    }
    else if (modes  & TUNER_MODE_SAT_DVB_S)
    {
        gSATFE.TunerDevice[satslot].mode = TUNER_MODE_SAT_DVB_S;
        gSATFE.TunerDevice[satslot].ConfiguredMode = TUNER_MODE_SAT_DVB_S;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVBS tuner",TUNER_DEVICE_NAME,satslot);
    }

#ifdef SHIM_CONFIG_ABS_SUPPORT
    else if (modes  & TUNER_MODE_ABS_S)
    {
        gSATFE.TunerDevice[satslot].mode = TUNER_MODE_ABS_S;
        gSATFE.TunerDevice[satslot].ConfiguredMode = TUNER_MODE_ABS_S;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a ABSS tuner",TUNER_DEVICE_NAME,satslot);
    }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");

    return;
}

/******************************************************************************
 * Function:      SHIMConfigureSatFe()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   - Get the tuner capabilities based on the supported mode.
 *                - Open the LNB devices, get the capabilities.
 *                - Attach the tuner to the LNB device
 *                - Configure the LNB with default polarization and band
 *                - Create a satellite fe task which monitors the tuner state
 ******************************************************************************/
HDI_STATUS SHIMConfigureSatFe(void)
{
    int no_lnbs=0;
    int lnb_index =0;
    int numLNBConnections=0;
    HDI_STATUS retval = OK;
    int num_devices = 0;

    uint32_t tmpModes = 0, bitPos = 0;
    int returnVal;

    TunerCapsEx     tunerCapsEx;
    TunerCapsV0     tunerCapsV0;
    TunerCapsV1     tunerCapsV1;
#ifdef SHIM_CONFIG_ABS_SUPPORT
    TunerCapsABSS   capsABSS;
    tunerCapsV1.u.reserved = (TunerCapsABSS *)&capsABSS;
#endif //SHIM_CONFIG_ABS_SUPPORT

    PROC_REGISTRY p = {"tuner", satellite_tuner_proc_read_handler,DEFAULT_PROC_BUFFER};

    /* There is no need for any semaphore protection in this API because this will be called during bootup and by a single thread only */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Total Sat Tuners[%d]", gTotalSatTuners);
    /* Copy the count of satellite tuners, into gSATFE.numTunerDevices */
    gSATFE.numTunerDevices = gTotalSatTuners;


    if(!IsBoxWakupFromPstandbySuspend )
    {
       /* Register with the proc interface an handler to the satellite tuner */
       proc_register_hndlr(&p);


        for(num_devices = 0; num_devices < gTotalSatTuners; num_devices++)
        {
#ifdef TUNER_GET_CAPS_EX_VERSIONS
            returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CAPS_EX_VERSIONS, &gSATFE.TunerDevice[num_devices].tunerVersion);
            if( returnVal != -1
              && gSATFE.TunerDevice[num_devices].tunerVersion != 0)
            {
                switch(gSATFE.TunerDevice[num_devices].tunerVersion)
                {
                    case TUNER_CAP_V0:
                    {
                        tunerCapsEx.version = TUNER_CAP_V0;
                        tunerCapsEx.capabilitySize = sizeof(TunerCapsV0);

                        tmpModes = gSATFE.TunerDevice[num_devices].mode;
                        bitPos=1;
                        while (tmpModes)
                        {
                            switch(tmpModes & bitPos)
                            {
                                case TUNER_MODE_SAT_DVB_S:
                                {
                                    tunerCapsV0.mode = TUNER_MODE_SAT_DVB_S;
                                    tunerCapsEx.capability = (void*) &tunerCapsV0;
                                    returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                                    if( returnVal == -1)
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                        "TUNER_GET_CAPS_EX - Can't determine SATELLITE FE capsEx for device no %d errno = %d", num_devices, errno);
                                    }
                                    else
                                    {
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin = tunerCapsV0.u.DVBS.frequencyMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax = tunerCapsV0.u.DVBS.frequencyMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin = tunerCapsV0.u.DVBS.symbolRateMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax = tunerCapsV0.u.DVBS.symbolRateMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs = tunerCapsV0.u.DVBS.fecs;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax= tunerCapsV0.u.DVBS.carrierLockTimeMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.signalStrengthMin = tunerCapsV0.u.DVBS.signalStrengthMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.signalStrengthMax = tunerCapsV0.u.DVBS.signalStrengthMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections = tunerCapsV0.u.DVBS.numLNBConnections;


                                        /* print the tuner capabilities */
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps frequency min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps SymbolRate min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin,
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps fec=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps carrierLockTimeMax=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps numLNBConnections=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections);
                                    }
                                }
                                break;

                                case TUNER_MODE_SAT_DVB_S2:
                                {
                                    tunerCapsV0.mode = TUNER_MODE_SAT_DVB_S2;
                                    tunerCapsEx.capability = (void*) &tunerCapsV0;
                                    returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                                    if( returnVal == -1)
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                        "TUNER_GET_CAPS_EX - Can't determine SATELLITE FE capsEx for device no %d errno = %d", num_devices, errno);
                                    }
                                    else
                                    {
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.modulations = tunerCapsV0.u.DVBS2.modulations;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin = tunerCapsV0.u.DVBS2.frequencyMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax = tunerCapsV0.u.DVBS2.frequencyMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMin = tunerCapsV0.u.DVBS2.symbolRateMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMax = tunerCapsV0.u.DVBS2.symbolRateMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.fecs = tunerCapsV0.u.DVBS2.fecs;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.carrierLockTimeMax= tunerCapsV0.u.DVBS2.carrierLockTimeMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin = tunerCapsV0.u.DVBS2.signalStrengthMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.signalStrengthMax = tunerCapsV0.u.DVBS2.signalStrengthMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections = tunerCapsV0.u.DVBS2.numLNBConnections;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.rollOff = tunerCapsV0.u.DVBS2.rollOff;

                                        /* print the tuner capabilities */
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps frequency min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps SymbolRate min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMin,
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps fec=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.fecs);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps carrierLockTimeMax=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.carrierLockTimeMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps numLNBConnections=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections);
                                    }
                                }
                                break;

                                default:
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"TERR tuner type not matched, searching for next SATTELITE tuner type!");
                                    break;
                            }

                            tmpModes = tmpModes & (~(bitPos));
                            bitPos =  bitPos << 1;
                        }

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        if(gSATFE.TunerDevice[num_devices].mode & TUNER_MODE_SAT_DVB_S2)
                        {
                            if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax) != OK)
                            {
                                /* Core is returning error noting is done since this call is just to update the core nothing else */
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                            }
                        }

                        else if(gSATFE.TunerDevice[num_devices].mode & TUNER_MODE_SAT_DVB_S)
                        {
                            if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax) != OK)
                            {
                                /* Core is returning error noting is done since this call is just to update the core nothing else */
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                            }
                        }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                    }
                    break;

                    case TUNER_CAP_V1:
                    {
                        tunerCapsEx.version = TUNER_CAP_V1;
                        tunerCapsEx.capabilitySize = sizeof(TunerCapsV1);

                        tmpModes = gSATFE.TunerDevice[num_devices].mode;
                        bitPos=1;
                        while (tmpModes)
                        {
                            switch(tmpModes & (bitPos))
                            {
                                case TUNER_MODE_SAT_DVB_S:
                                {
                                    tunerCapsV1.mode = TUNER_MODE_SAT_DVB_S;
                                    tunerCapsEx.capability = (void*) &tunerCapsV1;
                                    returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                                    if( returnVal == -1)
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                        "TUNER_GET_CAPS_EX - Can't determine SATELLITE FE capsEx for device no %d errno = %d", num_devices, errno);
                                    }
                                    else
                                    {
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin = tunerCapsV1.u.DVBS.frequencyMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax = tunerCapsV1.u.DVBS.frequencyMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin = tunerCapsV1.u.DVBS.symbolRateMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax = tunerCapsV1.u.DVBS.symbolRateMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs = tunerCapsV1.u.DVBS.fecs;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax= tunerCapsV1.u.DVBS.carrierLockTimeMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.signalStrengthMin = tunerCapsV1.u.DVBS.signalStrengthMin;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.signalStrengthMax = tunerCapsV1.u.DVBS.signalStrengthMax;
                                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections = tunerCapsV1.u.DVBS.numLNBConnections;


                                        /* print the tuner capabilities */
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps frequency min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps SymbolRate min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin,
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps fec=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps carrierLockTimeMax=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps numLNBConnections=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections);
                                    }



                                }
                                break;

                                case TUNER_MODE_SAT_DVB_S2:
                                {
                                    tunerCapsV1.mode = TUNER_MODE_SAT_DVB_S2;
                                    tunerCapsEx.capability = (void*) &tunerCapsV1;
                                    returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                                    if( returnVal == -1)
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                        "TUNER_GET_CAPS_EX - Can't determine SATELLITE FE capsEx for device no %d errno = %d", num_devices, errno);
                                    }
                                    else
                                    {
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.modulations = tunerCapsV1.u.DVBS2.modulations;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin = tunerCapsV1.u.DVBS2.frequencyMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax = tunerCapsV1.u.DVBS2.frequencyMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMin = tunerCapsV1.u.DVBS2.symbolRateMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMax = tunerCapsV1.u.DVBS2.symbolRateMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.fecs = tunerCapsV1.u.DVBS2.fecs;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.carrierLockTimeMax= tunerCapsV1.u.DVBS2.carrierLockTimeMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin = tunerCapsV1.u.DVBS2.signalStrengthMin;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.signalStrengthMax = tunerCapsV1.u.DVBS2.signalStrengthMax;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections = tunerCapsV1.u.DVBS2.numLNBConnections;
                                        gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.rollOff = tunerCapsV1.u.DVBS2.rollOff;

                                        /* print the tuner capabilities */
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps frequency min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps SymbolRate min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMin,
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps fec=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.fecs);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps carrierLockTimeMax=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.carrierLockTimeMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps numLNBConnections=%d",
                                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections);
                                    }
                                }
                                break;

#ifdef SHIM_CONFIG_ABS_SUPPORT
                                case TUNER_MODE_ABS_S:
                                {
                                    tunerCapsV1.mode = TUNER_MODE_ABS_S;
                                    tunerCapsEx.capability = (void*) &tunerCapsV1;
                                    returnVal = TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                                    if( returnVal == -1)
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                        "TUNER_GET_CAPS_EX - Can't determine SATELLITE FE capsEx for device no %d errno = %d", num_devices, errno);
                                    }
                                    else
                                    {
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMin = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->frequencyMin);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMax = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->frequencyMax);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMin = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->symbolRateMin);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMax = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->symbolRateMax);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.carrierLockTimeMax= (((TunerCapsABSS *)tunerCapsV1.u.reserved)->carrierLockTimeMax);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.signalStrengthMin = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->signalStrengthMin);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.signalStrengthMax = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->signalStrengthMax);
                                        gSATFE.TunerDevice[num_devices].abss_tuner_caps.numLNBConnections = (((TunerCapsABSS *)tunerCapsV1.u.reserved)->numLNBConnections);


                                        /* print the tuner capabilities */
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps frequency min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMin,
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMax);
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps SymbolRate min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMin,
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps carrierLockTimeMax=%d",
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.carrierLockTimeMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps signalStrength min=%d max=%d ",
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.signalStrengthMin,
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.signalStrengthMax);

                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps numLNBConnections=%d",
                                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.numLNBConnections);
                                    }



                                }
                                break;
#endif /* SHIM_CONFIG_ABS_SUPPORT */

                                default:
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"TERR tuner type not matched, searching for next SATELLITE tuner type!");
                                    break;
                            }

                            tmpModes = tmpModes & (~(bitPos));
                            bitPos =  bitPos << 1;
                        }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING                              \

                        if(gSATFE.TunerDevice[num_devices].mode & TUNER_MODE_SAT_DVB_S2)
                        {
                            if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax) != OK)
                            {
                                /* Core is returning error noting is done since this call is just to update the core nothing else */
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                            }
                        }

                        else if(gSATFE.TunerDevice[num_devices].mode & TUNER_MODE_SAT_DVB_S)
                        {
                            if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax) != OK)
                            {
                                /* Core is returning error noting is done since this call is just to update the core nothing else */
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                            }
                        }

#ifdef SHIM_CONFIG_ABS_SUPPORT
                        else if(gSATFE.TunerDevice[num_devices].mode & TUNER_MODE_ABS_S)
                        {
                            if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMin,
                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMax) != OK)
                            {
                                /* Core is returning error noting is done since this call is just to update the core nothing else */
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                            }
                        }
#endif /* SHIM_CONFIG_ABS_SUPPORT */
#endif /* SHIM_CONFIG_DEMUX_CAPS_REFACTORING */
                    }
                    break;

                    default:
                        returnVal = -1;
                        break;
                }

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
                /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
                if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CNR_CAPS,
                            &gSATFE.TunerDevice[num_devices].tunerCnrCaps) == -1)
                {
                    /* the tuner device does not support the ioctl */
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for sat-FE device %d errno = %d: %s",
                        (int)num_devices, errno, strerror(errno));

                    continue;
                 }

                 TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                                    gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMin,
                                    gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMax,
                                    gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrDelay,
                                    gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */
                if(returnVal == -1)
                {
                    TUNER_CLOSE(gSATFE.TunerDevice[num_devices].fd);
                    gSATFE.TunerDevice[num_devices].fd = -1;
                    gSATFE.TunerDevice[num_devices].mode = 0;
                    continue;
                }
            }
            else
#endif /*TUNER_GET_CAPS_EX_VERSIONS*/
            {
                /* Check if the tuner is a DVBS2 or DVBS tuner */
                if(gSATFE.TunerDevice[num_devices].mode  & TUNER_MODE_SAT_DVB_S2)
                {
                    /* The tuner is identified as a DVBS2 tuner, get the capabilities by calling TUNER_GET_CAPS and passing dvbs2_tuner_caps*/
                    gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.mode = TUNER_MODE_SAT_DVB_S2;

                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CAPS, &gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device %d. TUNER_GET_CAPS (DVB-S2) returned error %d",num_devices,errno);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device %d as we could not get the capabilites",num_devices);
                        TUNER_CLOSE(gSATFE.TunerDevice[num_devices].fd);
                        gSATFE.TunerDevice[num_devices].fd = -1;
                        gSATFE.TunerDevice[num_devices].mode = 0;
                        continue;
                    }

                    /* print the tuner capabilities */
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps frequency min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps SymbolRate min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMin,
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.symbolRateMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps fec=%d",
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.fecs);

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps carrierLockTimeMax=%d",
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.carrierLockTimeMax);

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 Tuner Caps numLNBConnections=%d",
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections);

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    /* Inform the core the max and min frequency range supported by the tuner device */
                    if(CORESetRfRangeXt(SATELLITE,num_devices,
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMin,
                            gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.frequencyMax) != OK)
                    {
                        /* Core is returning error noting is done since this call is just to update the core nothing else */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                    }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                    /* See if the tuner support dvbs also */
                    if ( gSATFE.TunerDevice[num_devices].mode  & TUNER_MODE_SAT_DVB_S)
                    {
                        gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.mode = TUNER_MODE_SAT_DVB_S;
                        if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CAPS, &gSATFE.TunerDevice[num_devices].dvbs_tuner_caps) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device %d. TUNER_GET_CAPS (DVBS) returned error %d",num_devices,errno);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device %d as we could not get the capabilites",num_devices);
                            TUNER_CLOSE(gSATFE.TunerDevice[num_devices].fd);
                            gSATFE.TunerDevice[num_devices].fd = -1;
                            gSATFE.TunerDevice[num_devices].mode = 0;
                            continue;
                        }
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps frequency min=%d max=%d ",
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps SymbolRate min=%d max=%d ",
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps fec=%d",
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs);

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps carrierLockTimeMax=%d",
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax);

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps numLNBConnections=%d",
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections);
                    }

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
                    /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CNR_CAPS,
                                &gSATFE.TunerDevice[num_devices].tunerCnrCaps) == -1)
                    {
                        /* the tuner device does not support the ioctl */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for sat-FE device %d errno = %d: %s",
                            (int)num_devices, errno, strerror(errno));

                        continue;
                     }

                     TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMin,
                                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMax,
                                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrDelay,
                                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */
                }
                else if ( gSATFE.TunerDevice[num_devices].mode  & TUNER_MODE_SAT_DVB_S)
                {
                    /* The tuner is identified as a DVBS tuner, get the capabilities by calling TUNER_GET_CAPS and passing dvbs_tuner_caps*/
                    gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.mode = TUNER_MODE_SAT_DVB_S;
                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CAPS, &gSATFE.TunerDevice[num_devices].dvbs_tuner_caps) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device %d. TUNER_GET_CAPS (DVBS) returned error %d",num_devices,errno);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device %d as we could not get the capabilites",num_devices);
                        TUNER_CLOSE(gSATFE.TunerDevice[num_devices].fd);
                        gSATFE.TunerDevice[num_devices].fd = -1;
                        gSATFE.TunerDevice[num_devices].mode = 0;
                        continue;
                    }

                    /* Both HDI and CDI are in units of kHz */
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps frequency min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps SymbolRate min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMin,
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.symbolRateMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps fec=%d",
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.fecs);

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps carrierLockTimeMax=%d",
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.carrierLockTimeMax);

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S Tuner Caps numLNBConnections=%d",
                            gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections);

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    /* Inform the core the max and min frequency range supported by the tuner device */
                    if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin,
                                gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMax) != OK)
                    {
                        /* Core is returning error noting is done since this call is just to update the core nothing else */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                    }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
                    /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CNR_CAPS,
                            &gSATFE.TunerDevice[num_devices].tunerCnrCaps) == -1)
                    {
                        /* the tuner device does not support the ioctl */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for sat-FE device %d errno = %d: %s",
                        (int)num_devices, errno, strerror(errno));

                        continue;
                    }

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMin,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMax,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrDelay,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */
                }

#ifdef SHIM_CONFIG_ABS_SUPPORT
                else if ( gSATFE.TunerDevice[num_devices].mode  & TUNER_MODE_ABS_S)
                {
                    /* The tuner is identified as a DVBS tuner, get the capabilities by calling TUNER_GET_CAPS and passing dvbs_tuner_caps*/
                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CAPS, &gSATFE.TunerDevice[num_devices].abss_tuner_caps) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device %d. TUNER_GET_CAPS (ABSS) returned error %d",num_devices,errno);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device %d as we could not get the capabilites",num_devices);
                        TUNER_CLOSE(gSATFE.TunerDevice[num_devices].fd);
                        gSATFE.TunerDevice[num_devices].fd = -1;
                        gSATFE.TunerDevice[num_devices].mode = 0;
                        continue;
                    }

                    /* Both HDI and CDI are in units of kHz */
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps frequency min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMin,
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps SymbolRate min=%d max=%d ",
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMin,
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.symbolRateMax);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps carrierLockTimeMax=%d",
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.carrierLockTimeMax);

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S Tuner Caps numLNBConnections=%d",
                            gSATFE.TunerDevice[num_devices].abss_tuner_caps.numLNBConnections);

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    /* Inform the core the max and min frequency range supported by the tuner device */
                    if(CORESetRfRangeXt(SATELLITE,num_devices,
                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMin,
                                gSATFE.TunerDevice[num_devices].abss_tuner_caps.frequencyMax) != OK)
                    {
                        /* Core is returning error noting is done since this call is just to update the core nothing else */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
                    }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
                    /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
                    if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CNR_CAPS,
                            &gSATFE.TunerDevice[num_devices].tunerCnrCaps) == -1)
                    {
                        /* the tuner device does not support the ioctl */
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for sat-FE device %d errno = %d: %s",
                        (int)num_devices, errno, strerror(errno));

                        continue;
                    }

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMin,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrMax,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrDelay,
                        gSATFE.TunerDevice[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */
                }
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                else
                {
                    /* Mode is not supported */
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Mode %x for device %s%d is not supported",gSATFE.TunerDevice[num_devices].mode,TUNER_DEVICE_NAME,num_devices);
                }

            }
        }
    }

    /* Find the lnbs each tuner can connect to. */
    for(num_devices = 0; num_devices < gTotalSatTuners; num_devices++)
    {
        /* Get the number of LNB's to which the tuner can connect to */
        if (TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[num_devices].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[num_devices].dvbs2_tuner_caps.u.DVBS2.numLNBConnections;
        }
        else if (TUNER_MODE_SAT_DVB_S & gSATFE.TunerDevice[num_devices].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.numLNBConnections;
        }

#ifdef SHIM_CONFIG_ABS_SUPPORT
        else if (TUNER_MODE_ABS_S & gSATFE.TunerDevice[num_devices].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[num_devices].abss_tuner_caps.numLNBConnections;
        }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

        /* Allocate memory to hold the number of tuner_connections */
        gSATFE.TunerDevice[num_devices].tuner_connections = FE_MALLOC((numLNBConnections*sizeof(int)));
        if (gSATFE.TunerDevice[num_devices].tuner_connections == NULL)
        {
            TUNER_DBG(ALL_FEATURES,LOG_FATAL,"Could not allocate memory of size %d bytes for device %d to hold tuner_connections",(numLNBConnections*sizeof(int)),num_devices);
            continue;
        }

        /* Initialize the tuner_connections to some invalid index */
        for(lnb_index =0;lnb_index < numLNBConnections;lnb_index++)
        {
            gSATFE.TunerDevice[num_devices].tuner_connections[lnb_index] = -1;
        }

        if (numLNBConnections)
        {
            /* Get the tuner connection ids */
            if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_GET_CONNECTION_IDS,gSATFE.TunerDevice[num_devices].tuner_connections) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not get the LNB Connection ids for tuner device no %d errno = %d",num_devices,errno);
            }
            else
            {
                /* Print the lnb ids the tuner can connect to */
                for(no_lnbs=0;no_lnbs<numLNBConnections;no_lnbs++)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Device %d can be connected to LNB device %d ",num_devices,gSATFE.TunerDevice[num_devices].tuner_connections[no_lnbs]);
                }
            }
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuner %s%d cannot attach to any LNB",TUNER_DEVICE_NAME,num_devices);
        }
    }


      retval = SHIMAttachLNBInNormalMode();

    if(retval != OK)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachLNBInNormalMode returned error. return value = %d",retval);
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval:%d", retval);
    return retval;
}


/******************************************************************************
 * Function:      HDISHIM_AttachLNB
 * Inputs:         device_no : index of the tuner device
 *            lnb_index  :index of the lnb device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 * Description:  This function attach the given LNB index to tuner device
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_AttachLNB( DEVICE_NO device_no, int lnb_index )
{
    char driver_path[NDS_MAX_DEV_LENGTH];
    char buff[NOTIFY_FD_BUFFER_SIZE]={0};
    HDI_STATUS HDIStatus = OK;
    int frontEndFD = 0;
    int feIndex;
    uint32_t modes = 0;
    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    do
    {
        /* Verify if the device_no is a valid device */
        if(device_no >= (DEVICE_NO)gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist. ", (int)device_no);
            HDIStatus = HARDWARE_RESTRICTION;
            break;
        }

        if ( gSATFE.TunerDevice[device_no].lnb_connection_id == lnb_index )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %d already attached to LNB %d",device_no,lnb_index);
            break;
        }

        //Remove the entry in pollfds
        memset(buff,0,sizeof(buff));
        strncpy(buff,STOP_POLLING_SAT_TUNERS,sizeof(buff));
        write(gtunerWriteFifoFd,buff,strlen(buff));

            OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                HDIStatus = NOT_OK;
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Removed the poll entries");

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        //close the front end device
        if (typeMap[device_no].fd != -1)
        {
            sprintf(driver_path, "%s%d", TUNER_DEVICE_NAME, (int)device_no);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before close the tuner, device path: %s, fd[%d]",driver_path,typeMap[device_no].fd);

            if (TUNER_CLOSE(typeMap[device_no].fd) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device :: %d %d\n",device_no, errno);
                HDIStatus = NOT_OK;
                break;
            }

            typeMap[device_no].fd = -1;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closed the tuner device :: %d\n",device_no);
        }
#else
        if (gTunerInfo[device_no].fd != -1)
        {
            sprintf(driver_path, "%s%d", TUNER_DEVICE_NAME, (int)device_no);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before close the tuner, device path: %s, fd[%d]",driver_path,gTunerInfo[device_no].fd);
            if (TUNER_CLOSE(gTunerInfo[device_no].fd) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device :: %d %d\n",device_no, errno);
                HDIStatus = NOT_OK;
                break;
            }
            gTunerInfo[device_no].fd = -1;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closed the tuner device :: %d\n",device_no);
        }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        /* open the front end device */
        sprintf(driver_path, "%s%d", TUNER_DEVICE_NAME, (int)device_no);

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"open the tuner, device path : %s",driver_path);

        if((frontEndFD = TUNER_OPEN(driver_path, O_RDWR))== -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Tuner device no %d not present errno = %d\n", device_no, errno);
            HDIStatus = NOT_OK;
            break;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," device num %d, fd = 0x%x OPEN OK\n", device_no, frontEndFD);

        /* determine if the front end is sat, cable etc */
        if(TUNER_IOCTL(frontEndFD, TUNER_GET_MODES, &modes ) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Can't determine Tuner mode for device no %d errno = %d\n", device_no, errno);
            TUNER_CLOSE(frontEndFD);/* Close the device and continue with the next front device open. */
            HDIStatus = NOT_OK;
            break;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Supported Modes :: %d\n", modes);

        switch(modes)
        {
            case TUNER_MODE_SAT_DVB_S:
            case TUNER_MODE_SAT_DVB_S2:
            case TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2:
            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                typeMap[device_no].fd = frontEndFD;
                feIndex = (typeMap[device_no].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);

                gSATFE.TunerDevice[feIndex].fd = frontEndFD;
                gSATFE.TunerDevice[feIndex].lock_requested =false;
                gSATFE.TunerDevice[feIndex].lock_status = SAT_FRONT_END_NOT_LOCKED;
                gSATFE.TunerDevice[feIndex].ConfiguredMode = 0;
                gSATFE.TunerDevice[feIndex].mode =0;

                if ( modes  & TUNER_MODE_SAT_DVB_S2 )
                {
                    /* DVBS-2 Support inherits DVBS. Hence when tuner supports DVB-S2 it may also support DVB-S also. */
                    gSATFE.TunerDevice[feIndex].mode = modes;
                    gSATFE.TunerDevice[feIndex].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVB-S2 tuner",TUNER_DEVICE_NAME,feIndex);
                }
                else if (modes  & TUNER_MODE_SAT_DVB_S)
                {
                    gSATFE.TunerDevice[feIndex].mode |= TUNER_MODE_SAT_DVB_S;
                    gSATFE.TunerDevice[feIndex].ConfiguredMode = TUNER_MODE_SAT_DVB_S;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVBS tuner",TUNER_DEVICE_NAME,feIndex);
                }
#else
                gTunerInfo[device_no].fd = frontEndFD;
                gTunerInfo[device_no].fe_type|= FRONTEND_SATELLITE;
                gTunerInfo[device_no].active_fe_type = FRONTEND_SATELLITE;
                gTunerInfo[device_no].phy_dev_no= device_no;
                gTunerInfo[device_no].isInserted = TRUE;
                feIndex  = gTunerInfo[device_no].satFeIndex;
                gSATFE.TunerDevice[feIndex].fd = frontEndFD;
                gSATFE.TunerDevice[feIndex].lock_requested =false;
                gSATFE.TunerDevice[feIndex].lock_status = SAT_FRONT_END_NOT_LOCKED;
                gSATFE.TunerDevice[feIndex].ConfiguredMode = 0;
                gSATFE.TunerDevice[feIndex].mode =0;
                if ( modes  & TUNER_MODE_SAT_DVB_S2 )
                {
                    gSATFE.TunerDevice[feIndex].mode = modes;
                    gSATFE.TunerDevice[feIndex].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVB-S2 tuner",TUNER_DEVICE_NAME,feIndex);
                }
                else if (modes  & TUNER_MODE_SAT_DVB_S)
                {
                    gSATFE.TunerDevice[feIndex].mode |= TUNER_MODE_SAT_DVB_S;
                    gSATFE.TunerDevice[feIndex].ConfiguredMode = TUNER_MODE_SAT_DVB_S;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVBS tuner",TUNER_DEVICE_NAME,feIndex);
                }

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                    "SATELLITE tuner: modes[0x%x] device_no[%d] fd[%d] SatIndex[%d]",
                    modes, device_no, gTunerInfo[device_no].fd,gTunerInfo[device_no].satFeIndex);
#endif /* SHIM_CONFIG_DEMUX_CAPS_REFACTORING */
            }
                break;

            default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unkown/Unsupported Tuner mode");
            break;
        }

        /* Now attach the tuner to the lnb device */
        if (TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_ATTACH_LNB, lnb_index) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_ATTACH_LNB returned failure %d while attaching tuner %d to LNB %d",errno,device_no,lnb_index);
            HDIStatus = NOT_OK;
            break;
        }

        /* Apply default setting to the LNB that is attached to this tuner */
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully attached Tuner %d to LNB %d",device_no,lnb_index);

        /* Assinging the LNB index to corresponding tuner device */
        gSATFE.TunerDevice[device_no].lnb_connection_id = lnb_index;

        /* Now set the default configuration (polarization/band) to the LNB device */
        HDIStatus = SHIMLNBConfigureDefaultValues(lnb_index,device_no);

        //Add the entries in pollfds
        memset(buff,0,sizeof(buff));
        strncpy(buff,POLL_SAT_TUNERS,sizeof(buff));
        write(gtunerWriteFifoFd,buff,strlen(buff));

        OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);

        if( OS_NO_ERR != os_err )
        {
                   TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                   HDIStatus = NOT_OK;
                   break;
        }
    }while(0);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %d", HDIStatus);

    return HDIStatus;
}

/******************************************************************************
 * Function:      SHIMAttachLNBInNormalMode
 * Inputs:
 * Ouputs:
 * Returns:
 * Description:
 *
 ******************************************************************************/
HDI_STATUS SHIMAttachLNBInNormalMode(void)
{
    int device_no = 0;
    HDI_STATUS retval = OK;
    int lnb_index =0;
    int connection_index = -1;
    int numLNBConnections=0;
    int no_of_connection_ids =0;
    int maxUsedLnbCount=0;
    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    /* For each tuner we now attach a LNB   */
    for(device_no = 0; device_no < gTotalSatTuners; device_no++)
    {
        if (TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.numLNBConnections;
        }
        else if (TUNER_MODE_SAT_DVB_S & gSATFE.TunerDevice[device_no].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.numLNBConnections;
        }
#ifdef SHIM_CONFIG_ABS_SUPPORT
        else if (TUNER_MODE_ABS_S & gSATFE.TunerDevice[device_no].mode)
        {
            numLNBConnections = gSATFE.TunerDevice[device_no].abss_tuner_caps.numLNBConnections;
        }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

             maxUsedLnbCount   =   0;
        connection_index = -1;
        for(lnb_index = 0; lnb_index<gSATFE.numLnbDevices; lnb_index++)
        {
            /* See if the tuner can attach to any of the reported LNBs */
            for(no_of_connection_ids =0; no_of_connection_ids<numLNBConnections; no_of_connection_ids++)
            {
                if( gSATFE.TunerDevice[device_no].tuner_connections[no_of_connection_ids] == lnb_index )
                {
                    /* If tuner is capable to connect to this LNB, check if lnb is already conn' to a tuner */
                    if( gSATFE.lnbDevice[lnb_index].numTunersConnected == 0 )
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %d can be attached to LNB %d",device_no,lnb_index);
                        connection_index = no_of_connection_ids;
                        lnb_index = gSATFE.numLnbDevices; /*to break from the outer for loop. */
                    }
                    else /* If LNB is used already then try to find an alternative LNB which is conected to tuner already. */
                    {
                                           /* when we first enter this for loop or when the number of LNB attached to the tunner
                            is less that to the previous one then we will try to attach to that LNB. */

                        /* Validated by maximum LNB is being used, previous we only assigned connection_index = no_of_connection_ids; */

                        if( ( maxUsedLnbCount == 0 ) || ( maxUsedLnbCount > gSATFE.lnbDevice[lnb_index].numTunersConnected ) )
                        {
                            maxUsedLnbCount  = gSATFE.lnbDevice[lnb_index].numTunersConnected;
                            connection_index = no_of_connection_ids;
                        }
                    }
                    break; /* Break the loop since we found a matching LNB.  */
                }
            }
        }

        if(connection_index == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not find a free LNB Device for Tuner %d. Hence not attaching to any LNB",device_no);
            /* TBD - Handle the error scenarios */
        }
        else
        {
            /* connection_index, identifies the lnb_id to which the tuner has to be connected */
            lnb_index = gSATFE.TunerDevice[device_no].tuner_connections[connection_index];

            /* Now attach the tuner to the lnb device */
            if (TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_ATTACH_LNB,
                        gSATFE.TunerDevice[device_no].tuner_connections[connection_index]) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_ATTACH_LNB returned failure %d while attaching tuner %d to LNB %d",errno,device_no,lnb_index);
                retval = NOT_OK;
                break;
            }
            else
            {
                gSATFE.TunerDevice[device_no].lnb_connection_id = gSATFE.TunerDevice[device_no].tuner_connections[connection_index];

                /* Apply default setting to the LNB that is attached to this tuner */
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully attached Tuner %d to LNB %d",device_no,lnb_index);

        OSSemPend(gSATFE.lnbDevice[lnb_index].lnb_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
                    retval = NOT_OK;
                    break;
        }

                /* Now set the default configuration (polarization/band) to the LNB device */
                SHIMLNBConfigureDefaultValues(lnb_index,device_no);

        os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
        }
            }
        }
    }

    /* After successful no of LNB initialization is completed we need to set this global variable to TRUE to avoid reporting of the LNB Modes repeatedly */

    g_SHIM_IsLNBInitialized = TRUE;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Exit. Return value : %d", retval);
    return retval;
}

/******************************************************************************
 * Function:      satellite_tuner_proc_read_handler
 * Inputs:         buffer into which the satellite tuner details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for tuner device.
 *                    This would be invoked when the user is interested in the state of the device.
 ******************************************************************************/
void satellite_tuner_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int buf_len=0,i,sat_tuner_index;
    UBYTE os_err;

     for (i=0;i<SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;i++)
     {
        OSSemPend(gSATFE.TunerDevice[i].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if (OS_NO_ERR != os_err)
        {
            buf_len += sprintf(buf+buf_len,"Failed to acquire the semaphore for Front end device: %d \r\n",i);
            return;
        }

         buf_len += sprintf(buf+buf_len,"Satellite Tuner: %d \r\n",i);
         buf_len += sprintf(buf+buf_len,"\t Connected LNB id: %d \r\n",gSATFE.TunerDevice[i].lnb_connection_id);
         buf_len += sprintf(buf+buf_len,"\t Device in Use: %s \r\n",(gSATFE.TunerDevice[i].in_use == TRUE)?"TRUE":"FALSE");

         if (gSATFE.TunerDevice[i].in_use)
         {
              buf_len += sprintf(buf+buf_len,"\t Number of XConnections sharing the device : %d \r\n",gSATFE.TunerDevice[i].num_shares);
              for (sat_tuner_index=0;sat_tuner_index<gSATFE.TunerDevice[i].num_shares;sat_tuner_index++)
              {
                  buf_len += sprintf(buf+buf_len,"\t XConnection: %ld \r\n",gSATFE.TunerDevice[i].xconnection[sat_tuner_index]);
              }

              if (gSATFE.TunerDevice[i].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
             {
                buf_len += sprintf(buf+buf_len,"\t Configured Mode: %s \r\n","DVB_S2");
             }
             if (gSATFE.TunerDevice[i].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
             {
                buf_len += sprintf(buf+buf_len,"\t Configured Mode: %s \r\n","DVB_S");
             }
 #ifdef SHIM_CONFIG_ABS_SUPPORT
             else if(gSATFE.TunerDevice[i].ConfiguredMode & TUNER_MODE_ABS_S)
             {
                buf_len += sprintf(buf+buf_len,"\t Configured Mode: %s \r\n","ABS_S");
             }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

              buf_len += sprintf(buf+buf_len,"\t Lock Status: %s \r\n",(gSATFE.TunerDevice[i].lock_status==SAT_FRONT_END_LOCKED)?"LOCKED":"NOT_LOCKED");
         }

         OSSemPost(gSATFE.TunerDevice[i].sat_fe_sem);
     }
}
#endif

#ifdef CABLE_FRONTEND_SUPPORTED
/******************************************************************************
 * Function:      SHIMInitializeCableFe()
 * Inputs:        device number, fd, mode supported
 * Ouputs:        None
 * Returns:       None
 * Description:   Initializes the cable structure with corresponding values.
 ******************************************************************************/
void SHIMInitializeCableFe(int device,int frontEndFD, uint32_t modes,int cableslot,char *devname,BOOLEAN bIsUSBType)
{
    int xconnection_index =0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"device no %d, frontendFD %d, modes = 0x%x",device,frontEndFD,modes);

    /* Initialize the Satellite front-end structure with default values */
    gCABLEFE[cableslot].fd = frontEndFD;
    gCABLEFE[cableslot].in_use = FALSE;
    gCABLEFE[cableslot].lock_status = CABLE_FRONT_END_NOT_LOCKED;
    gCABLEFE[cableslot].bIsPluggable = bIsUSBType;
    gCABLEFE[cableslot].IsInserted  = TRUE;



    /*Only copy the devicename for the first time*/
    strcpy(gCABLEFE[cableslot].devicename,devname);


    /* Create a semaphore with initial value 1 so its immediately available */
    if ( NULL == gCABLEFE[cableslot].cable_fe_sem )
    {
        gCABLEFE[cableslot].cable_fe_sem = OSSemCreate(1);

        if(gCABLEFE[cableslot].cable_fe_sem ==NULL)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for CABLE tuner");
        return;
    }
    }

    gCABLEFE[cableslot].lock_requested = FALSE;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    memset(&gCABLEFE[cableslot].tunerCnrCaps,
                    0,
                    sizeof(gCABLEFE[cableslot].tunerCnrCaps));
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    for(xconnection_index = 0 ;xconnection_index < MAX_TUNER_XCONNECTIONS ; xconnection_index++)
    {
        gCABLEFE[cableslot].xconnection[xconnection_index] = XCONNECTION_INVALID;
    }

    gCABLEFE[cableslot].num_shares = 0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Tuner %d supported modes = 0x%x",cableslot,modes);

    if (modes & TUNER_MODE_CAB_ANNEX_A)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner %d is a TUNER_MODE_CAB_ANNEX_A tuner",cableslot);
        gCABLEFE[cableslot].mode = TUNER_MODE_CAB_ANNEX_A;
    }
    else if (modes & TUNER_MODE_CAB_ANNEX_B)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner %d is a TUNER_MODE_CAB_ANNEX_B tuner",cableslot);
        gCABLEFE[cableslot].mode = TUNER_MODE_CAB_ANNEX_B;
    }
    else if (modes & TUNER_MODE_CAB_ANNEX_C)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner %d is a TUNER_MODE_CAB_ANNEX_C tuner",cableslot);
        gCABLEFE[cableslot].mode = TUNER_MODE_CAB_ANNEX_C;
    }
    else if (modes & TUNER_MODE_CAB_ANNEX_D)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner %d is a TUNER_MODE_CAB_ANNEX_D tuner",cableslot);
        gCABLEFE[cableslot].mode = TUNER_MODE_CAB_ANNEX_D;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");
    return;
}

/******************************************************************************
 * Function:      SHIMConfigureCableFe()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   - Get the tuner capabilities based on the supported modes.
 *                - Inform the core the max and min frequencies.
 *                - Create a cable front end task
 ******************************************************************************/
HDI_STATUS SHIMConfigureCableFe(void)
{
    int num_devices = 0;
    int retVal = 0;

    TunerCapsEx     tunerCapsEx;
    TunerCapsV0     tunerCapsV0;
    TunerCapsV1     tunerCapsV1;

       PROC_REGISTRY p = {"tuner", cable_tuner_proc_read_handler,DEFAULT_PROC_BUFFER};

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

       /* Register with the proc interface an handler to the satellite tuner */
       proc_register_hndlr(&p);

    /* Get the capabilities of cable tuner and update it in data structure. */
    for(num_devices = 0; num_devices < gTotalCableTuners; num_devices++)
    {
        gCABLEFE[num_devices].tuner_caps.mode = gCABLEFE[num_devices].mode;

#ifdef TUNER_GET_CAPS_EX_VERSIONS
        retVal = TUNER_IOCTL(gCABLEFE[num_devices].fd, TUNER_GET_CAPS_EX_VERSIONS, &gCABLEFE[num_devices].tunerVersion);
        if( retVal != -1)
        {
            /* close the device and reset the descrptor so that it will not be used any more. */

            switch(gCABLEFE[num_devices].tunerVersion)
            {
                case TUNER_CAP_V0:
                {
                    tunerCapsEx.version = TUNER_CAP_V0;
                    tunerCapsEx.capabilitySize = sizeof(TunerCapsV0);

                    tunerCapsV0.mode = gCABLEFE[num_devices].mode;
                    tunerCapsEx.capability = (void*) &tunerCapsV0;

                    if( (tunerCapsV0.mode == TUNER_MODE_CAB_ANNEX_A) || \
                        (tunerCapsV0.mode == TUNER_MODE_CAB_ANNEX_B) || \
                        (tunerCapsV0.mode == TUNER_MODE_CAB_ANNEX_C) || \
                        (tunerCapsV0.mode == TUNER_MODE_CAB_ANNEX_D))
                    {
                        retVal = TUNER_IOCTL(gCABLEFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                        if( retVal == -1)
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                            "TUNER_GET_CAPS_EX - Can't determine Cable FE capsEx for device no %d errno = %d", num_devices, errno);
                        }
                        else
                        {
                            gCABLEFE[num_devices].tuner_caps.u.cable.modulations = tunerCapsV0.u.cable.modulations;
                            gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMin = tunerCapsV0.u.cable.frequencyMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMax = tunerCapsV0.u.cable.frequencyMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMin = tunerCapsV0.u.cable.symbolRateMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMax = tunerCapsV0.u.cable.symbolRateMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.carrierLockTimeMax= tunerCapsV0.u.cable.carrierLockTimeMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMin = tunerCapsV0.u.cable.signalStrengthMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMax = tunerCapsV0.u.cable.signalStrengthMax;
                        }
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"Cable tuner type not matched, tunerMode:%d ", tunerCapsV0.mode);
                    }
                }
                break;

                case TUNER_CAP_V1:
                {
                    tunerCapsEx.version = TUNER_CAP_V1;
                    tunerCapsEx.capabilitySize = sizeof(TunerCapsV1);

                    tunerCapsV1.mode = gCABLEFE[num_devices].mode;
                    tunerCapsEx.capability = (void*) &tunerCapsV1;

                    if( (tunerCapsV1.mode == TUNER_MODE_CAB_ANNEX_A) || \
                        (tunerCapsV1.mode == TUNER_MODE_CAB_ANNEX_B) || \
                        (tunerCapsV1.mode == TUNER_MODE_CAB_ANNEX_C) || \
                        (tunerCapsV1.mode == TUNER_MODE_CAB_ANNEX_D))
                    {
                        retVal = TUNER_IOCTL(gCABLEFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                        if( retVal == -1)
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                            "TUNER_GET_CAPS_EX - Can't determine Cable FE capsEx for device no %d errno = %d", num_devices, errno);
                        }
                        else
                        {
                            gCABLEFE[num_devices].tuner_caps.u.cable.modulations = tunerCapsV1.u.cable.modulations;
                            gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMin = tunerCapsV1.u.cable.frequencyMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMax = tunerCapsV1.u.cable.frequencyMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMin = tunerCapsV1.u.cable.symbolRateMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMax = tunerCapsV1.u.cable.symbolRateMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.carrierLockTimeMax= tunerCapsV1.u.cable.carrierLockTimeMax;
                            gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMin = tunerCapsV1.u.cable.signalStrengthMin;
                            gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMax = tunerCapsV1.u.cable.signalStrengthMax;
                        }
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"Cable tuner type not matched, tunerMode:%d", tunerCapsV1.mode);
                    }
                }
                break;

                default:
                    retVal = -1;
                    break;
            }

            if(retVal == -1)
            {
    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                    "TUNER_GET_CAPS_EX_VERSIONS - Can't determine Cable FE version for device no %d errno = %d", num_devices, errno);
                close(gCABLEFE[num_devices].fd);
                gCABLEFE[num_devices].fd=-1;
                gCABLEFE[num_devices].mode = 0;
                continue;
            }
        }


    else
#endif
    {
        retVal = TUNER_IOCTL(gCABLEFE[num_devices].fd,TUNER_GET_CAPS,&gCABLEFE[num_devices].tuner_caps);
        if( retVal == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CAPS returned error %d for tuner device %d",errno,num_devices);
            /* close the device and reset the descriptor so that it will not be used any more. */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the device %d as there was an error in getting the capabilities",num_devices);
            TUNER_CLOSE(gCABLEFE[num_devices].fd);
            gCABLEFE[num_devices].fd =-1;
            gCABLEFE[num_devices].mode = 0;
            continue;
        }
    }


        /* Both HDI and CDI are in units of kHz */
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-C Tuner Capabilities: num_devices:%d. mode:%d",num_devices,gCABLEFE[num_devices].mode);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-C: Frequency min:%d max:%d-SymbolRate min:%d, max:%d",
                gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMin,
                gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMax,
                gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMin,
                gCABLEFE[num_devices].tuner_caps.u.cable.symbolRateMax);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-C: Signal Strength min:%d, max:%d",
                gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMin,
                gCABLEFE[num_devices].tuner_caps.u.cable.signalStrengthMax);

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-C Tuner Caps carrierLockTimeMax=%d",
                gCABLEFE[num_devices].tuner_caps.u.cable.carrierLockTimeMax);

#ifndef     SHIM_CONFIG_DEMUX_CAPS_REFACTORING

        /* Inform core the max and min frequency range */
        if(CORESetRfRangeXt(CABLE,num_devices,
                    gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMin,
                    gCABLEFE[num_devices].tuner_caps.u.cable.frequencyMax) != OK)
        {
            /* Core is returning error noting is done since this call is just to update the core nothing else */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfRangeXt returned error for device %d",num_devices);
        }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
            /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
            if(TUNER_IOCTL(gCABLEFE[num_devices].fd, TUNER_GET_CNR_CAPS,
                    &gCABLEFE[num_devices].tunerCnrCaps) == -1)
            {
                /* the tuner device does not support the ioctl */
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for cable-FE device %d errno = %d: %s",
                (int)num_devices, errno, strerror(errno));

                continue;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cable-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                    gCABLEFE[num_devices].tunerCnrCaps.cnrMin,
                    gCABLEFE[num_devices].tunerCnrCaps.cnrMax,
                    gCABLEFE[num_devices].tunerCnrCaps.cnrDelay,
                    gCABLEFE[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif    /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");
    return OK;
}

/******************************************************************************
 * Function:      cable_tuner_proc_read_handler
 * Inputs:         buffer into which the cable tuner details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for tuner device.
 *                    This would be invoked when the user is interested in the state of the device.
 ******************************************************************************/
void cable_tuner_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int buf_len=0,i,idx;
    UBYTE os_err;

     for (i=0;i<SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;i++)
     {
     OSSemPend(gCABLEFE[i].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if (OS_NO_ERR != os_err)
        {
            buf_len += sprintf(buf+buf_len,"Failed to acquire the semaphore for Front end device: %d \r\n",i);
            return;
        }

         buf_len += sprintf(buf+buf_len,"Cable Tuner: %d \r\n",i);
         buf_len += sprintf(buf+buf_len,"\t Device in Use: %s \r\n",(gCABLEFE[i].in_use == TRUE)?"TRUE":"FALSE");

         if (gCABLEFE[i].in_use)
         {
              buf_len += sprintf(buf+buf_len,"\t Number of XConnections sharing the device : %d \r\n",gCABLEFE[i].num_shares);
              for (idx=0;idx<gCABLEFE[i].num_shares;idx++)
              {
                  buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",gCABLEFE[i].xconnection[idx]);
              }

              buf_len += sprintf(buf+buf_len,"\t Configured Mode: %d \r\n",gCABLEFE[i].mode);
              buf_len += sprintf(buf+buf_len,"\t Lock Status: %s \r\n",(gCABLEFE[i].lock_status==CABLE_FRONT_END_LOCKED)?"LOCKED":"NOT_LOCKED");
         }

         OSSemPost(gCABLEFE[i].cable_fe_sem);
     }
}
#endif


#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
void SHIMInitializeTerrestrialFe(int device,int frontEndFD, uint32_t modes,int Terrslot,char *devname,BOOLEAN bIsUSBType)
{
    int xconnection_index =0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"device:%d frontEndFD:%d modes:%d Terrslot:%d devname:%s bIsUSBType:%d",
                            device,frontEndFD,modes,Terrslot,devname,bIsUSBType);


    gTERRFE[Terrslot].in_use = FALSE;
    gTERRFE[Terrslot].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
    gTERRFE[Terrslot].lock_requested = FALSE;
    gTERRFE[Terrslot].configuredMode = 0; /* configuredMode only updated when the request has made from higher layer */
    gTERRFE[Terrslot].bIsPluggable = bIsUSBType;
    gTERRFE[Terrslot].IsInserted = TRUE;

    /*Only copy the devicename for the first time*/
    strcpy(gTERRFE[Terrslot].devicename,devname);


    /* Create a semaphore with initial value 1 so its immediately available */
    if ( NULL == gTERRFE[Terrslot].terr_fe_sem )
    {
        gTERRFE[Terrslot].terr_fe_sem = OSSemCreate(1);

        if(gTERRFE[Terrslot].terr_fe_sem ==NULL)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for TER tuner");
        return;
    }
    }

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    memset(&gTERRFE[Terrslot].tunerCnrCaps,
                    0,
                    sizeof(gTERRFE[Terrslot].tunerCnrCaps));
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
#ifdef SHIM_USB_TUNER_SUPPORT
    memset(&gTERRFE[Terrslot].usbtunerCnrCaps,
                    0,
                    sizeof(gTERRFE[Terrslot].usbtunerCnrCaps));
#endif /* SHIM_USB_TUNER_SUPPORT */
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    for(xconnection_index = 0 ;xconnection_index < MAX_TUNER_XCONNECTIONS ; xconnection_index++)
    {
        gTERRFE[Terrslot].xconnection[xconnection_index] = XCONNECTION_INVALID;
    }

    gTERRFE[Terrslot].num_shares = 0;

    gTERRFE[Terrslot].fd = frontEndFD;
    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Tuner %d supported modes = 0x%x",Terrslot, modes);

    /* Currently both DVB-T & ATSC-T tuners are in the same FE device is not considered!! */


    if (modes & TUNER_MODE_TER_DVB_T)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"tuner%d is a TUNER_MODE_TER_DVB_T tuner",Terrslot);
        if ( !gTERRFE[Terrslot].bIsPluggable )
        {
            gTERRFE[Terrslot].modes = TUNER_MODE_TER_DVB_T;
        }
#ifdef SHIM_USB_TUNER_SUPPORT
        else
       {
            gTERRFE[Terrslot].modes = XUSB_TUNER_MODE_TER_DVB_T;
       }
#endif /* SHIM_USB_TUNER_SUPPORT */
    }

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
    if (modes & TUNER_MODE_TER_DVB_T2)
    {
        gTERRFE[gTotalTerrestrialTuners].modes |= TUNER_MODE_TER_DVB_T2;
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"tuner%d has DVB_T2 mode",gTotalTerrestrialTuners);
    }
#endif


    if (modes & TUNER_MODE_TER_ATSC)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"tuner%d is a TUNER_MODE_TER_ATSC tuner",Terrslot);
        gTERRFE[Terrslot].modes = TUNER_MODE_TER_ATSC;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
    if( modes & TUNER_MODE_TER_ISDB_T)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "tuner%d is a TUNER_MODE_TER_ISDB_T tuner", Terrslot);
        gTERRFE[Terrslot].modes = TUNER_MODE_TER_ISDB_T;
    }
#endif
    return;
}

HDI_STATUS SHIMConfigureTerrFe(void)
{
    int num_devices = 0;
    int retVal = 0;
    uint32_t tmpModes = 0, bitPos = 0;
    TunerCapsEx     tunerCapsEx;
    TunerCapsV0     tunerCapsV0;
    TunerCapsV1     tunerCapsV1;


    /* Get the capabilities of Terrestrial tuner and update it in data structure. */
    for(num_devices = 0; num_devices < gTotalTerrestrialTuners; num_devices++)
    {
        gTERRFE[num_devices].tuner_caps.mode = gTERRFE[num_devices].modes;

#ifdef TUNER_GET_CAPS_EX_VERSIONS
        retVal = TUNER_IOCTL(gTERRFE[num_devices].fd, TUNER_GET_CAPS_EX_VERSIONS, &gTERRFE[num_devices].tunerVersion);
        if( retVal != -1)
        {


        switch(gTERRFE[num_devices].tunerVersion)
        {
            case TUNER_CAP_V0:
            {
                tunerCapsEx.version = TUNER_CAP_V0;
                tunerCapsEx.capabilitySize = sizeof(TunerCapsV0);

                    tmpModes = gTERRFE[num_devices].modes;
                    bitPos=1;
                    while (tmpModes)
                    {
                        switch(tmpModes & bitPos)
                        {
                            case TUNER_MODE_TER_DVB_T:
                            {
                                tunerCapsV0.mode = TUNER_MODE_TER_DVB_T;
                                tunerCapsEx.capability = (void*) &tunerCapsV0;
                                retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);

                            if( retVal == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                            }
                            else
                            {
                                gTERRFE[num_devices].tuner_caps.u.DVBT.modulations = tunerCapsV0.u.DVBT.modulations;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMin = tunerCapsV0.u.DVBT.frequencyMin;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMax = tunerCapsV0.u.DVBT.frequencyMax;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.codeRates = tunerCapsV0.u.DVBT.codeRates;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.carrierLockTimeMax= tunerCapsV0.u.DVBT.carrierLockTimeMax;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMin = tunerCapsV0.u.DVBT.signalStrengthMin;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMax = tunerCapsV0.u.DVBT.signalStrengthMax;
                            }
                        }
                        break;

                        case TUNER_MODE_TER_ATSC:
                        {
                            tunerCapsV0.mode = TUNER_MODE_TER_ATSC;
                            tunerCapsEx.capability = (void*) &tunerCapsV0;

                            retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                            if( retVal == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                                "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                            }
                            else
                            {
                                gTERRFE[num_devices].tuner_caps.u.ATSC.modulations = tunerCapsV0.u.ATSC.modulations;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.fecs = tunerCapsV0.u.ATSC.fecs;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMin = tunerCapsV0.u.ATSC.frequencyMin;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMax = tunerCapsV0.u.ATSC.frequencyMax;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.carrierLockTimeMax= tunerCapsV0.u.ATSC.carrierLockTimeMax;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMin = tunerCapsV0.u.ATSC.signalStrengthMin;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMax = tunerCapsV0.u.ATSC.signalStrengthMax;
                            }
                        }
                        break;

                        default:
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"TERR tuner type not matched, searching for next TERR tuner type!");
                            break;
                    }

                    tmpModes = tmpModes & (~(bitPos));
                    bitPos =  bitPos << 1;
                }
            }
            break;

            case TUNER_CAP_V1:
            {
                tunerCapsEx.version = TUNER_CAP_V1;
                tunerCapsEx.capabilitySize = sizeof(TunerCapsV1);

                    tmpModes = gTERRFE[num_devices].modes;
                    bitPos=1;
                    while (tmpModes)
                    {
                        switch(tmpModes & (bitPos))
                        {
                            case TUNER_MODE_TER_DVB_T:
                            {
                                tunerCapsV1.mode = TUNER_MODE_TER_DVB_T;
                                tunerCapsEx.capability = (void*) &tunerCapsV1;

                            retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                            if(retVal == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                                "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                            }
                            else
                            {
                                gTERRFE[num_devices].tuner_caps.u.DVBT.modulations = tunerCapsV1.u.DVBT.modulations;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMin = tunerCapsV1.u.DVBT.frequencyMin;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMax = tunerCapsV1.u.DVBT.frequencyMax;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.codeRates = tunerCapsV1.u.DVBT.codeRates;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.carrierLockTimeMax= tunerCapsV1.u.DVBT.carrierLockTimeMax;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMin = tunerCapsV1.u.DVBT.signalStrengthMin;
                                gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMax = tunerCapsV1.u.DVBT.signalStrengthMax;
                            }
                        }
                        break;

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                        case TUNER_MODE_TER_DVB_T2:
                        {
                            tunerCapsV1.mode = TUNER_MODE_TER_DVB_T2;
                            tunerCapsEx.capability = (void*) &tunerCapsV1;

                            retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                            if(retVal == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                                "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                            }
                            else
                            {
                                gTERRFE[num_devices].capsDVBT2.frequencyMin = tunerCapsV1.u.DVBT2.frequencyMin;
                                gTERRFE[num_devices].capsDVBT2.frequencyMax = tunerCapsV1.u.DVBT2.frequencyMax;
                                gTERRFE[num_devices].capsDVBT2.carrierLockTimeMax = tunerCapsV1.u.DVBT2.carrierLockTimeMax;
                                gTERRFE[num_devices].capsDVBT2.bandwidths = tunerCapsV1.u.DVBT2.bandwidths;
                                gTERRFE[num_devices].capsDVBT2.signalStrengthMin = tunerCapsV1.u.DVBT2.signalStrengthMin;
                                gTERRFE[num_devices].capsDVBT2.signalStrengthMax = tunerCapsV1.u.DVBT2.signalStrengthMax;
                            }
                        }
                        break;
#endif

                        case TUNER_MODE_TER_ATSC:
                        {
                            tunerCapsV1.mode = TUNER_MODE_TER_ATSC;
                            tunerCapsEx.capability = (void*) &tunerCapsV1;

                            retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                            if(retVal == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                                "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                            }
                            else
                            {
                                gTERRFE[num_devices].tuner_caps.u.ATSC.modulations = tunerCapsV1.u.ATSC.modulations;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.fecs = tunerCapsV1.u.ATSC.fecs;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMin = tunerCapsV1.u.ATSC.frequencyMin;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMax = tunerCapsV1.u.ATSC.frequencyMax;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.carrierLockTimeMax= tunerCapsV1.u.ATSC.carrierLockTimeMax;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMin = tunerCapsV1.u.ATSC.signalStrengthMin;
                                gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMax = tunerCapsV1.u.ATSC.signalStrengthMax;
                            }
                        }
                        break;

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                            case TUNER_MODE_TER_ISDB_T:
                            {
                                tunerCapsV1.mode = TUNER_MODE_TER_ISDB_T;
                                tunerCapsEx.capability = (void*) &tunerCapsV1;

                                retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS_EX,&tunerCapsEx);
                                if(retVal == -1)
                                {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                                        "TUNER_GET_CAPS_EX - Can't determine Terr FE capsEx for device no %d errno = %d", num_devices, errno);
                                }
                                else
                                {
                                    gTERRFE[num_devices].capsISDBT.frequencyMin = tunerCapsV1.u.ISDBT.frequencyMin;
                                    gTERRFE[num_devices].capsISDBT.frequencyMax = tunerCapsV1.u.ISDBT.frequencyMax;
                                    gTERRFE[num_devices].capsISDBT.carrierLockTimeMax = tunerCapsV1.u.ISDBT.carrierLockTimeMax;
                                    gTERRFE[num_devices].capsISDBT.isdbtFeatures = tunerCapsV1.u.ISDBT.isdbtFeatures;
                                    gTERRFE[num_devices].capsISDBT.bandwidths = tunerCapsV1.u.ISDBT.bandwidths;
                                    gTERRFE[num_devices].capsISDBT.signalStrengthMin = tunerCapsV1.u.ISDBT.signalStrengthMin;
                                    gTERRFE[num_devices].capsISDBT.signalStrengthMax = tunerCapsV1.u.ISDBT.signalStrengthMax;
                                }
                            }
                                break;
#endif
                            default:
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"TERR tuner type not matched, searching for next TERR tuner type!");
                                break;
                        }

                        tmpModes = tmpModes & (~(bitPos));
                        bitPos =  bitPos << 1;
                    }
                }
                    break;

            default:
                retVal = -1;
                break;
        }

            if(retVal == -1)
            {
                close(gTERRFE[num_devices].fd);
                gTERRFE[num_devices].fd=-1;
                gTERRFE[num_devices].modes = 0;

                continue;
            }
        }
    else
#endif
{
        retVal = TUNER_IOCTL(gTERRFE[num_devices].fd,TUNER_GET_CAPS,&gTERRFE[num_devices].tuner_caps);
        if( retVal == -1)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                  "TerrUpdateCaps - Can't determine Terr FE caps for device no %d errno = %d", num_devices, errno);
            /* close the device and reset the descrptor so that it will not be used any more. */
            close(gTERRFE[num_devices].fd);
            gTERRFE[num_devices].fd=-1;
            gTERRFE[num_devices].modes = 0;
            continue;
        }

}
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"TERRESTRIAL Tuner Capabilities: device_no:%d mode:%d",
                            num_devices, gTERRFE[num_devices].modes);
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
        if (gTERRFE[num_devices].modes & TUNER_MODE_TER_DVB_T2)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"DVB-T2: frequency min:%d max:%d",
                        gTERRFE[num_devices].capsDVBT2.frequencyMin,
                        gTERRFE[num_devices].capsDVBT2.frequencyMax);

            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                        "DVB-T2:bandwidths [%d] carrierLockTimeMax[%d] Signal-Strength: min[%d] max[%d]",
                        gTERRFE[num_devices].capsDVBT2.bandwidths,
                        gTERRFE[num_devices].capsDVBT2.carrierLockTimeMax,
                        gTERRFE[num_devices].capsDVBT2.signalStrengthMin,
                        gTERRFE[num_devices].capsDVBT2.signalStrengthMax);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

            /* Inform the core the max and min frequency range */
            if(CORESetRfRangeXt(TERRESTRIAL,num_devices,
                        gTERRFE[num_devices].capsDVBT2.frequencyMin,
                        gTERRFE[num_devices].capsDVBT2.frequencyMax) != OK)
            {
                /* Core is returning error noting is done since this call is just to update the core nothing else */
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"CORESetRfRangeXt failure device no %d errno = %d", num_devices, errno);
            }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        }
#endif

        if (gTERRFE[num_devices].modes & TUNER_MODE_TER_DVB_T)
        {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"DVB-T: frequency min:%d max:%d",
                      gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMin,
                      gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMax);

                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"DVB-T:modulations qam: %d, psk: %d, analogue : %d, vsb: %d",
                      gTERRFE[num_devices].tuner_caps.u.DVBT.modulations.qam,
                      gTERRFE[num_devices].tuner_caps.u.DVBT.modulations.psk,
                      gTERRFE[num_devices].tuner_caps.u.DVBT.modulations.analogue,
                      gTERRFE[num_devices].tuner_caps.u.DVBT.modulations.vsb);

            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"DVB-T:codeRates [%d] carrierLockTimeMax [%d] Signal-Strength: min[%d] max[%d]",
                        gTERRFE[num_devices].tuner_caps.u.DVBT.codeRates,
                        gTERRFE[num_devices].tuner_caps.u.DVBT.carrierLockTimeMax,
                        gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMin,
                        gTERRFE[num_devices].tuner_caps.u.DVBT.signalStrengthMax);
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            /* Inform the core the max and min frequency range */
            if(CORESetRfRangeXt(TERRESTRIAL,num_devices,
                        gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMin,
                        gTERRFE[num_devices].tuner_caps.u.DVBT.frequencyMax) != OK)
            {
                /* Core is returning error noting is done since this call is just to update the core nothing else */
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"CORESetRfRangeXt failure device no %d errno = %d", num_devices, errno);
            }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        }

        if (gTERRFE[num_devices].modes & TUNER_MODE_TER_ATSC)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"ATSC-T: frequency min:%d max:%d",
                        gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMin,
                        gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMax);

                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"ATSC-T: modulations qam: %d, psk: %d, analogue: %d, vsb: %d",
                      gTERRFE[num_devices].tuner_caps.u.ATSC.modulations.qam,
                      gTERRFE[num_devices].tuner_caps.u.ATSC.modulations.psk,
                      gTERRFE[num_devices].tuner_caps.u.ATSC.modulations.analogue,
                      gTERRFE[num_devices].tuner_caps.u.ATSC.modulations.vsb);

                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"ATSC-T: fecs[%d] carrierLockTimeMax[%d] Signal Strength min[%d] max[%d]",
                        gTERRFE[num_devices].tuner_caps.u.ATSC.fecs,
                        gTERRFE[num_devices].tuner_caps.u.ATSC.carrierLockTimeMax,
                        gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMin,
                        gTERRFE[num_devices].tuner_caps.u.ATSC.signalStrengthMin);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                      /* Inform the core the max and min frequency range */
                if(CORESetRfRangeXt(TERRESTRIAL,num_devices,
                            gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMin,
                            gTERRFE[num_devices].tuner_caps.u.ATSC.frequencyMax) != OK)
                {
                    /* Core is returning error noting is done since this call is just to update the core nothing else */
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"CORESetRfRangeXt failure device no %d errno = %d", num_devices, errno);
                }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            }
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
            if (gTERRFE[num_devices].modes & TUNER_MODE_TER_ISDB_T)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"ISDB-T: frequency min:%d max:%d",
                                gTERRFE[num_devices].capsISDBT.frequencyMin,
                                gTERRFE[num_devices].capsISDBT.frequencyMax);

                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                                "ISDB-T: bandwidths [%d] carrierLockTimeMax[%d] isdbtFeatures[%d] Signal-Strength: min[%d] max[%d]",
                                gTERRFE[num_devices].capsISDBT.bandwidths,
                                gTERRFE[num_devices].capsISDBT.carrierLockTimeMax,
                                gTERRFE[num_devices].capsISDBT.isdbtFeatures,
                                gTERRFE[num_devices].capsISDBT.signalStrengthMin,
                                gTERRFE[num_devices].capsISDBT.signalStrengthMax);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                /* Inform the core the max and min frequency range */
                if(CORESetRfRangeXt(TERRESTRIAL,num_devices,
                                                gTERRFE[num_devices].capsISDBT.frequencyMin,
                                                gTERRFE[num_devices].capsISDBT.frequencyMax) != OK)
                {
                    /* Core is returning error noting is done since this call is just to update the core nothing else */
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"CORESetRfRangeXt failure device no %d errno = %d", num_devices, errno);
                }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            }
#endif

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    /* Get the current tuner cnr capabilites by calling TUNER_GET_CNR_CAPS */
        if(TUNER_IOCTL(gTERRFE[num_devices].fd, TUNER_GET_CNR_CAPS,
                &gTERRFE[num_devices].tunerCnrCaps) == -1)
        {
            /* the tuner device does not support the ioctl */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR_CAPS failure for Terrestrial-FE device %d errno = %d: %s",
                (int)num_devices, errno, strerror(errno));

            continue;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terrestrial-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
                            gTERRFE[num_devices].tunerCnrCaps.cnrMin,
                            gTERRFE[num_devices].tunerCnrCaps.cnrMax,
                            gTERRFE[num_devices].tunerCnrCaps.cnrDelay,
                            gTERRFE[num_devices].tunerCnrCaps.cnrScaleFactor);
#endif    /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */
    }

return OK;
}
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
void getTypeByIndex(int fe_index, int *typeIndex, FRONTEND_TYPE *type)
{

    *type = typeMap[fe_index].active_frontend_type;

    switch(typeMap[fe_index].active_frontend_type)
    {
        case SHIM_SATELLITE_FE:
            *typeIndex = (typeMap[fe_index].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);
            break;
        case SHIM_CABLE_FE:
            *typeIndex = ((typeMap[fe_index].indexWithinFEType >> SHIM_CABLE_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
            break;
        case SHIM_TERRESTRIAL_FE:
            *typeIndex = ((typeMap[fe_index].indexWithinFEType >> SHIM_TERRESTRIAL_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
            break;
        case SHIM_INVALID_FE:
        default:
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"active FE type[INVALID] fe-index[%d] typeIndex[%d]", fe_index, *typeIndex);
            *typeIndex = SHIM_INVALID_FE_INDEX;
            break;
    }
    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"active FE type[%d] fe-index[%d] typeIndex[%d]", *type, fe_index, *typeIndex);
    return;
}
    #else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
void getTypeByIndex(int fe_index, int *typeIndex, FRONTEND_TYPE_EX *type)
{
    *type = gTunerInfo[fe_index].active_fe_type;
      switch(gTunerInfo[fe_index].active_fe_type)
    {
        case FRONTEND_SATELLITE:
            *typeIndex = (gTunerInfo[fe_index].satFeIndex);
            break;
        case FRONTEND_CABLE:
            *typeIndex = ((gTunerInfo[fe_index].cableFeIndex));
            break;
        case FRONTEND_TERRISTRIAL:
            *typeIndex = ((gTunerInfo[fe_index].TerrFeIndex));
            break;
        case FRONTEND_INVALID:
        default:
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"active FE type[INVALID] fe-index[%d] typeIndex[%d]", fe_index, *typeIndex);
            *typeIndex = FRONTEND_INVALID;
            break;
    }

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"active FE type[%d] fe-index[%d] typeIndex[%d]", *type, fe_index, *typeIndex);
    return;
}

#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
/******************************************************************************
 * Function:      getTypeByFD
 * Inputs:         fd
 * Ouputs:        Frontend typeIndex and its type
 * Returns:       None
 * Description:  Function to get the frontend type index and its type by using FD.
 *
 ******************************************************************************/
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
void getTypeByFD(int fd, int *typeIndex, FRONTEND_TYPE *type)
{
    int device_no;
    for (device_no=0;device_no<gTotalTuners;device_no++)
    {

        if (typeMap[device_no].fd == fd)
        {
            switch(typeMap[device_no].active_frontend_type)
            {
                case SHIM_SATELLITE_FE:
                    *typeIndex = (typeMap[device_no].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);
                break;

                case SHIM_CABLE_FE:
                    *typeIndex = ((typeMap[device_no].indexWithinFEType >> SHIM_CABLE_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                break;

                case SHIM_TERRESTRIAL_FE:
                    *typeIndex = ((typeMap[device_no].indexWithinFEType >> SHIM_TERRESTRIAL_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                break;

                case SHIM_INVALID_FE:
                default:
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"active FE type[INVALID] fd[%d] typeIndex[%d]", fd, *typeIndex);
                    *typeIndex = SHIM_INVALID_FE_INDEX;
                break;
            }

            *type = typeMap[device_no].active_frontend_type;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"active FE type[%d] fd[%d] typeIndex[%d]", *type, fd, *typeIndex);
        }
    }
    return;
}

#else  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
void getTypeByFD(int fd, int *typeIndex, FRONTEND_TYPE_EX *type)
{
    int device_no;
    for (device_no=0;device_no<gTotalTuners;device_no++)
    {
        if (gTunerInfo[device_no].fd==fd)
        {
            switch(gTunerInfo[device_no].fe_type)
            {
                case FRONTEND_SATELLITE:
                *typeIndex = gTunerInfo[device_no].satFeIndex;
                break;

                case FRONTEND_CABLE:
                *typeIndex = gTunerInfo[device_no].cableFeIndex;
                break;

                case FRONTEND_TERRISTRIAL:
                *typeIndex = gTunerInfo[device_no].TerrFeIndex;
                break;

                case FRONTEND_INVALID:
                default:
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"active FE type[INVALID] fd[%d] typeIndex[%d]", fd, *typeIndex);
                break;
            }
            *type = gTunerInfo[device_no].fe_type;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"active FE type[%d] fd[%d] typeIndex[%d]", *type, fd, *typeIndex);
        }

    }
    return;
}
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/



#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
UBYTE  SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_TYPE frontendType)
{
    UBYTE minTimeTunerIndex = 0;
    UBYTE  tunerIndex;

    switch(frontendType)
    {
        case SHIM_SATELLITE_FE:
        {
#ifndef SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS
            for(tunerIndex = 0; tunerIndex < gTotalSatTuners; tunerIndex++)
            {
                if((tunerIndex+1) < gTotalSatTuners)
                {
                    if( gSATFE.TunerDevice[minTimeTunerIndex].lock_status != SAT_FRONT_END_LOCKED
                        && gSATFE.TunerDevice[tunerIndex+1].lock_status != SAT_FRONT_END_LOCKED)
                    {
                        if (gSATFE.TunerDevice[tunerIndex+1].requestTimeInMSec < gSATFE.TunerDevice[minTimeTunerIndex].requestTimeInMSec)
                        {
                            minTimeTunerIndex = tunerIndex + 1;
                    }
                }
                else
                {
                        if(gSATFE.TunerDevice[tunerIndex+1].lock_status != SAT_FRONT_END_LOCKED)
                    {
                            minTimeTunerIndex = tunerIndex + 1;
                        }
                    }
                    }
                else
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[SATELLITE_FE] device_no[%d]", minTimeTunerIndex);
                }
            }
#else
            ULONG minTime = 0;
       for(tunerIndex = 0; tunerIndex < gTotalSatTuners; tunerIndex++)
       {
            if (((tunerIndex+1) < gTotalSatTuners)
                && gSATFE.TunerDevice[tunerIndex+1].requestTimeInMSec < gSATFE.TunerDevice[tunerIndex].requestTimeInMSec)
              {
            if ((minTime == 0)
                        ||(minTime > gSATFE.TunerDevice[tunerIndex + 1].requestTimeInMSec))
            {
                minTime = gSATFE.TunerDevice[tunerIndex + 1].requestTimeInMSec;
                        minTimeTunerIndex = tunerIndex + 1;
            }
              }
                else
              {
            if ((minTime == 0)
                        ||(minTime > gSATFE.TunerDevice[tunerIndex].requestTimeInMSec))
            {
                minTime = gSATFE.TunerDevice[tunerIndex].requestTimeInMSec;
                        minTimeTunerIndex = tunerIndex;
            }
              }
       }
#endif
        }
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[SATELLITE_FE] device_no[%d]", minTimeTunerIndex);
        break;

        case SHIM_CABLE_FE:
        {
        }
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[CABLE_FE] device_no[%d]", minTimeTunerIndex);
        break;

        case SHIM_TERRESTRIAL_FE:
        {
        }
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[TERRESTRIAL_FE] device_no[%d]", minTimeTunerIndex);
        break;

        case SHIM_INVALID_FE:
        default:
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[INVALID_FE] device_no[%d]", minTimeTunerIndex);
        break;
    }

    return minTimeTunerIndex;
}
#else  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
UBYTE  SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_TYPE_EX frontendType)
    {
        UBYTE minTimeTunerIndex = 0;
        UBYTE  tunerIndex;
        switch(frontendType)
        {
            case FRONTEND_SATELLITE:
            {
#ifndef SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS
                for(tunerIndex = 0; tunerIndex < gTotalSatTuners; tunerIndex++)
                {
                    if((tunerIndex+1) < gTotalSatTuners)
                    {
                        if( gSATFE.TunerDevice[minTimeTunerIndex].lock_status != SAT_FRONT_END_LOCKED
                            && gSATFE.TunerDevice[tunerIndex+1].lock_status != SAT_FRONT_END_LOCKED)
                        {
                            if (gSATFE.TunerDevice[tunerIndex+1].requestTimeInMSec < gSATFE.TunerDevice[minTimeTunerIndex].requestTimeInMSec)
                            {
                                minTimeTunerIndex = tunerIndex + 1;
                        }
                    }
                    else
                    {
                            if(gSATFE.TunerDevice[tunerIndex+1].lock_status != SAT_FRONT_END_LOCKED)
                        {
                                minTimeTunerIndex = tunerIndex + 1;
                            }
                        }
                        }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[SATELLITE_FE] device_no[%d]", minTimeTunerIndex);
                    }
                }
#else   /*SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS*/
                ULONG minTime = 0;
           for(tunerIndex = 0; tunerIndex < gTotalSatTuners; tunerIndex++)
           {
                if (((tunerIndex+1) < gTotalSatTuners)
                    && gSATFE.TunerDevice[tunerIndex+1].requestTimeInMSec < gSATFE.TunerDevice[tunerIndex].requestTimeInMSec)
                  {
                if ((minTime == 0)
                            ||(minTime > gSATFE.TunerDevice[tunerIndex + 1].requestTimeInMSec))
                {
                    minTime = gSATFE.TunerDevice[tunerIndex + 1].requestTimeInMSec;
                            minTimeTunerIndex = tunerIndex + 1;
                }
                  }
                    else
                  {
                if ((minTime == 0)
                            ||(minTime > gSATFE.TunerDevice[tunerIndex].requestTimeInMSec))
                {
                    minTime = gSATFE.TunerDevice[tunerIndex].requestTimeInMSec;
                            minTimeTunerIndex = tunerIndex;
                }
                  }
           }
#endif   /*SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS*/
            }
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[SATELLITE_FE] device_no[%d]", minTimeTunerIndex);
            break;
            case FRONTEND_CABLE:
            {
            }
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[CABLE_FE] device_no[%d]", minTimeTunerIndex);
            break;
            case FRONTEND_TERRISTRIAL:
            {
            }
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[TERRESTRIAL_FE] device_no[%d]", minTimeTunerIndex);
            break;
            case FRONTEND_INVALID:
            default:
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"FE type[INVALID_FE] device_no[%d]", minTimeTunerIndex);
            break;
        }
        return minTimeTunerIndex;
    }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif


/* Functions are not used */
#ifdef SHIM_NO_CODE
static int getOtherFEOfSameType(int device_index, FRONTEND_TYPE type)
{
    int device_no;

    for(device_no=device_index; device_no<gTotalTuners; device_no++)
    {
        if (typeMap[device_no].type == type)
            return device_no;
    }

    return -1;
}

static void swapFE(int index1, int index2)
{
    TYPE_MAP temp;

    temp = typeMap[index1];
    typeMap[index1] =  typeMap[index2];
    typeMap[index2] = temp;

    return;
}
#endif /* SHIM_NO_CODE */

void CreateHybridFrontEndTask(void *pdata)
{
    UBYTE os_err;
    int typeIndex =  SHIM_INVALID_FE;
    int frontend_index;
    int pollTimeout = TUNER_POLL_FOR_ONE_SECOND, pollval;
    unsigned int cablePollTimeOut, satPollTimeOut, terrPollTimeOut;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    FRONTEND_TYPE type =  SHIM_INVALID_FE;
#else
    FRONTEND_TYPE_EX type = FRONTEND_INVALID;
#endif
    unsigned int totalPollNumFds = 0;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    unsigned int NoOFfdsToPoll  = 0;
    unsigned int poll_timer      =0;
    SHIM_POLL_MODE PNPPollState = POLL_NORMAL;
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
    unsigned int totalsizeofpollfds=0;

    struct pollfd *pollfds = NULL;
    char buff[NOTIFY_FD_BUFFER_SIZE];
#ifdef SAT_FRONTEND_SUPPORTED
    bool pollSatTuners = TRUE;
    bool pollfdsChanged = FALSE;
    struct pollfd *satpollfds=NULL;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    struct pollfd *cablepollfds=NULL;
    int numCablePollFds;
#endif

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    struct pollfd *terrpollfds=NULL;
#endif

    bool isMultiModeTunerPresent = FALSE;
    bool pollfdsChangedForDualModeTuner = FALSE;
    char readMessage[NOTIFY_FD_BUFFER_SIZE];
    int readTunerFd,Ispluggable = 0;

    bool satEvent, cableEvent, terrEvent, taskWakenUp, InvalidType;

#ifndef SHIM_USB_TUNER_SUPPORT
    totalsizeofpollfds = sizeof(struct pollfd) * (gTotalHwTuners +  1);  /*Extra FD for FIFO */
#else
    totalsizeofpollfds = sizeof(struct pollfd) * (gTotalHwTuners + SHIM_MAX_NUM_OF_USB_FRONTEND + 1);  /*Extra FD for FIFO */
#endif /* SHIM_USB_TUNER_SUPPORT */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

#ifdef SAT_FRONTEND_SUPPORTED
    if(( g_SHIM_tuner_sync_sem=OSSemCreate(0))==NULL)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for tuner");
        return;
    }
#endif

    if(( g_SHIM_multi_mode_tuner_sync_sem=OSSemCreate(0))==NULL)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for tuner");
        return;
    }

    pollfds = (struct pollfd *)malloc(totalsizeofpollfds);
    if(pollfds == NULL)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR," Malloc failed - Unable to Allocate memory");
        return;
    }

    memset(pollfds,0,totalsizeofpollfds);

    if (OpenFifo("/fifo/tuner", &gtunerReadFifoFd, &gtunerWriteFifoFd) == -1)
    {
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Creation of the /fifo/tuner failed");
    }

    SHIM_IsMultiModeTuner(&isMultiModeTunerPresent);

    while(1)
    {
#ifdef SAT_FRONTEND_SUPPORTED
        satpollfds=NULL;
#endif

#ifdef CABLE_FRONTEND_SUPPORTED
        cablepollfds=NULL;
        numCablePollFds = 0;
#endif

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        terrpollfds=NULL;
#endif

        cablePollTimeOut = satPollTimeOut = terrPollTimeOut = TUNER_POLL_INFINITE_TIMEOUT;

        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, "sat_tuners[%d] cable_tuners[%d] terrestrial_tuners[%d]",gTotalSatTuners,gTotalCableTuners,gTotalTerrestrialTuners);
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, "num_Total_tuners = %d\n",gTotalTuners);

        totalPollNumFds = 0;

#if defined(TERRESTRIAL_FRONTEND_SUPPORTED) || defined(SAT_FRONTEND_SUPPORTED) || defined(CABLE_FRONTEND_SUPPORTED)
#ifndef STBS
        /* the pollfd is used for the FIFO */
        pollfds[0].fd = gtunerReadFifoFd; /* read FD of the FIFO */
        pollfds[0].events = POLLIN;
        pollfds[0].revents = 0;

        ++totalPollNumFds; /* an extra FD for the FIFO */

#if 0
#ifdef CABLE_FRONTEND_SUPPORTED
        numCablePollFds = 1;
#endif /* CABLE_FRONTEND_SUPPORTED */
#endif/*#if 0*/

        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"feIndex:%d R/W pollfd[].fd:%d", totalPollNumFds-1, pollfds[totalPollNumFds-1].fd);
#endif /* STBS */
#endif

        /*TODO: The below handling for assingining the address based on the active frontend type is not proper,
         * may create problem in the dual mode tuners case. Need to handle it properly.
         */
        /* Subscription of events on all the Tuners */
        for(frontend_index = 0; frontend_index < gTotalTuners; frontend_index++)
        {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            getTypeByIndex(frontend_index, &typeIndex, &type);
#else
       getTypeByIndex(frontend_index, &typeIndex, &type);
#endif       /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            switch(type)
            {
#ifdef SAT_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                case SHIM_SATELLITE_FE:
#else
        case FRONTEND_SATELLITE:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                {
                    if (pollSatTuners)
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Subscribing Satellite Tuner Events"
                        "on device %d, Type index %d", frontend_index, typeIndex);

                        if ((TUNER_IOCTL(gSATFE.TunerDevice[typeIndex].fd,
                            TUNER_SUBSCRIBE_EVENTS, ( TUNER_EVENT_CARRIER_LOCKED | TUNER_EVENT_CARRIER_UNLOCKED |
                            TUNER_EVENT_DEMOD_LOCKED | TUNER_EVENT_DEMOD_UNLOCKED |
                            TUNER_EVENT_SYNC_LOCKED | TUNER_EVENT_SYNC_UNLOCKED
#ifdef ENABLE_DCSS_REPROGRAMMING
                            |TUNER_EVENT_SMATV_CARRIER_FOUND | TUNER_EVENT_SMATV_NO_CARRIER
#endif /*ENABLE_DCSS_REPROGRAMMING*/
                        )))== -1)
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe Satellite Tuner Events"
                            "on device %d, Type index %d", frontend_index, typeIndex);
                            continue;
                        }

                        pollfds[totalPollNumFds].fd = gSATFE.TunerDevice[typeIndex].fd;
                        pollfds[totalPollNumFds].events = POLLPRI;
                        pollfds[totalPollNumFds].revents = 0;

                        if (!satpollfds)
                        {
                            satpollfds = &pollfds[totalPollNumFds];
                        }

                ++totalPollNumFds;
                    }
                }
                break;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                case SHIM_CABLE_FE:
#else
        case FRONTEND_CABLE:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Subscribing Cable FE Events "
                    "on device %d, Typeindex %d fd[%d] numCablePollFds[%d]", frontend_index, typeIndex,gCABLEFE[typeIndex].fd, numCablePollFds+1);

                    if(TUNER_IOCTL ( gCABLEFE[typeIndex].fd, TUNER_SUBSCRIBE_EVENTS,
                        ( TUNER_EVENT_CARRIER_LOCKED |
                        TUNER_EVENT_CARRIER_UNLOCKED |
                        TUNER_EVENT_DEMOD_LOCKED |
                        TUNER_EVENT_DEMOD_UNLOCKED |
                        TUNER_EVENT_SYNC_LOCKED |
                        TUNER_EVENT_SYNC_UNLOCKED |
                        TUNER_EVENT_SCAN_LOCKED |
                        TUNER_EVENT_SCAN_FAILED)) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe cable Tuner Events on device %d", frontend_index);
                        continue;
                    }

                    pollfds[totalPollNumFds].fd = gCABLEFE[typeIndex].fd;
                    pollfds[totalPollNumFds].events = POLLPRI;
                    pollfds[totalPollNumFds].revents = 0;

                    if (!cablepollfds)
                        cablepollfds = &pollfds[totalPollNumFds];

                   ++numCablePollFds;
            ++totalPollNumFds;
                }
                break;
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                case SHIM_TERRESTRIAL_FE:
#else
        case FRONTEND_TERRISTRIAL:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Subscribing Terr FE Events "
                    "on device %d, Typeindex %d fd[%d]", frontend_index, typeIndex, gTERRFE[typeIndex].fd);

                    if ( !gTERRFE[typeIndex].bIsPluggable )
                    {
                    if(TUNER_IOCTL (gTERRFE[typeIndex].fd, TUNER_SUBSCRIBE_EVENTS,
                        ( TUNER_EVENT_CARRIER_LOCKED |
                        TUNER_EVENT_CARRIER_UNLOCKED |
                        TUNER_EVENT_DEMOD_LOCKED |
                        TUNER_EVENT_DEMOD_UNLOCKED |
                        TUNER_EVENT_SYNC_LOCKED |
                        TUNER_EVENT_SYNC_UNLOCKED |
                        TUNER_EVENT_SCAN_LOCKED |
                        TUNER_EVENT_SCAN_FAILED)) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe Terrestrial Tuner Events on device %d", frontend_index);
                        continue;
                    }
                    }
#ifdef SHIM_USB_TUNER_SUPPORT
                    else
                    {
                        if(xusb_tuner_subscribe_events(gTERRFE[typeIndex].fd,(XUSB_TUNER_EVENT_CARRIER_LOCKED |
                            XUSB_TUNER_EVENT_CARRIER_UNLOCKED |
                            XUSB_TUNER_EVENT_DEMOD_LOCKED |
                            XUSB_TUNER_EVENT_DEMOD_UNLOCKED |
                            XUSB_TUNER_EVENT_SYNC_LOCKED |
                            XUSB_TUNER_EVENT_SYNC_UNLOCKED)) == -1 )
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe Terrestrial USB Tuner Events on device %d", frontend_index);
                            continue;
                        }
                    }
#endif /* SHIM_USB_TUNER_SUPPORT */

                    pollfds[totalPollNumFds].fd = gTERRFE[typeIndex].fd;
                    pollfds[totalPollNumFds].events = POLLPRI;
                    pollfds[totalPollNumFds].revents = 0;

                    if (!terrpollfds)
                        terrpollfds = &pollfds[totalPollNumFds];

            ++totalPollNumFds;
                }
                break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

                default:
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Invalid Frontend type! FE events are not subscribed for the device[%d] ", frontend_index);
                    break;
            }
        }


#if defined(CABLE_FRONTEND_SUPPORTED) || defined(TERRESTRIAL_FRONTEND_SUPPORTED)
        if (GetTunerStableLockPeriod(&uiTunerStableLockPeriod) !=OK )
        {
            uiTunerStableLockPeriod = DEFAULT_STABLE_LOCK_PERIOD;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Tuner Stable lock period is not configured in the userio.cfg file. \
            Using the default value of %d ms",DEFAULT_STABLE_LOCK_PERIOD);
        }
        else
        {
            /* If an invalid/wrong value is configured for uiTunerStableLockPeriod in userio.cfg file, reset the value to default value */
            if (uiTunerStableLockPeriod > 5*1000)  /* 5 seconds */
                uiTunerStableLockPeriod = DEFAULT_STABLE_LOCK_PERIOD;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Tuner Stable lock period is %d ms (configured in the userio.cfg file)",uiTunerStableLockPeriod);
        }
        if (GetTunerNoLockTimeOut(&uiTunerNoLockTimeOut) !=OK )
        {
            uiTunerNoLockTimeOut = DEFAULT_NO_LOCK_TIMEOUT_PERIOD;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Tuner no lock timeout period is not configured in the userio.cfg file. \
            Using the default value of %d ms",DEFAULT_NO_LOCK_TIMEOUT_PERIOD);
        }
        else
        {
            /* If an invalid/wrong value is configured for uiTunerNoLockTimeOut in userio.cfg file, reset the value to default value */
            if (uiTunerNoLockTimeOut > 5*1000)  /* 5 seconds */
                uiTunerNoLockTimeOut = DEFAULT_NO_LOCK_TIMEOUT_PERIOD;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Tuner no lock timeout period is %d ms (configured in the userio.cfg file)",uiTunerNoLockTimeOut);
        }
#endif /* CABLE_FRONTEND_SUPPORTED || TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef SAT_FRONTEND_SUPPORTED
        if (pollfdsChanged)
        {
            os_err = (UBYTE)OSSemPost(g_SHIM_tuner_sync_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR," Tuner Sync Sem OSSemPost failure %d",os_err);
                continue;
            }
            pollfdsChanged = FALSE;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Posted the g_SHIM_tuner_sync_sem Semaphore");
        }
#endif /* SAT_FRONTEND_SUPPORTED */

        if (TRUE == isMultiModeTunerPresent
            && TRUE == pollfdsChangedForDualModeTuner)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"posting tuner_sync_sem Tuner device");

            os_err = (UBYTE)OSSemPost(g_SHIM_multi_mode_tuner_sync_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR," Tuner Sync Sem OSSemPost failure %d",os_err);
                continue;
            }

            pollfdsChangedForDualModeTuner = FALSE;
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"Posted the dual mode tuner sync Semaphore");
        }

        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Total Number of items to be polled :: %d",totalPollNumFds);

        while(TRUE)
        {
            cableEvent = satEvent = terrEvent = taskWakenUp = InvalidType = FALSE;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
         if( POLL_SUSPEND == PNPPollState  )
         {
               poll_timer       = -1; /* Infinite Timeout */
               NoOFfdsToPoll        =   1;
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
            OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"<Suspend> CreateHybridFrontEndTask");
         }
         else
         {
              NoOFfdsToPoll = totalPollNumFds;
              poll_timer       = pollTimeout;
         }
            pollval = poll(pollfds, NoOFfdsToPoll, poll_timer);
#else
            pollval = poll(pollfds, totalPollNumFds, pollTimeout);
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
            if (pollval < 0)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Frontend tuner poll failed");
                continue;
            }
            else if(pollval > 0)
            {
                BOOLEAN bIsFifoEvent = FALSE;

                /* check it any events available in FIFO fd */
                 if (pollfds[0].revents == POLLIN)
                {
#ifndef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
                    bIsFifoEvent = TRUE;
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
                    memset(buff,0,sizeof(buff));
                    read(gtunerReadFifoFd, buff, sizeof(buff));
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"READING TUNER POLL EVENTS [%s]", buff);
                if( 0 == strcmp(buff, SHIM_POLL_SUSPEND) )
                {
                    PNPPollState = POLL_SUSPEND;
                    continue;
                 }
                else if( 0 == strcmp(buff, SHIM_POLL_RE_START) )
                {
                    PNPPollState = POLL_NORMAL;
                    totalPollNumFds = 0;
#ifdef ENABLE_DRIVER_SYNC
                    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
                    OSSemPost(driver_sync_sem);
#endif /* #ifdef ENABLE_DRIVER_SYNC */
                    break;
                }
                else
                {
                    bIsFifoEvent = TRUE;
                }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Data read-fifoFD[%d] :: %s",gtunerReadFifoFd, buff);
                }

#ifdef SAT_FRONTEND_SUPPORTED
          if ( TRUE == bIsFifoEvent )
                {
                    if (strcmp(buff,STOP_POLLING_SAT_TUNERS) == 0)
                    {
                        pollSatTuners = FALSE;
                        pollfdsChanged = TRUE;
                        break;
                    }
                    else if (strcmp(buff,POLL_SAT_TUNERS) == 0)
                    {
                        pollSatTuners = TRUE;
                        pollfdsChanged = TRUE;
                        break;
                    }
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
                    else if (strcmp(buff,TUNE_LOCK_REQUEST) == 0)
                    {
                        pollSatTuners = TRUE;
                        pollfdsChanged = TRUE;
                        break;
                    }
#endif
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_WARNING,"Received unknown message not for SAT notify FD[%d] :: %s",notifyFD[0], buff);
                    }
                }
#endif /* SAT_FRONTEND_SUPPORTED */

/*TODO: Should check the correct terrestrial string to set terrevent wake up*/
#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
                if ( (TRUE == bIsFifoEvent) && (strcmp(buff,POLL_TERR_AUTO_MOD) == 0) )
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"The Terrestrial Tune Request with Auto called ");
                    terrEvent = TRUE;
                    taskWakenUp = TRUE;
                }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED && !CABLE_FRONTEND_SUPPORTED */

#ifdef SHIM_USB_TUNER_SUPPORT
                if ( TRUE == bIsFifoEvent )
                {
                    /*TODO:Handling needed for multiple DTT tuner add/remove cases*/
                    if ( 0 != strstr(buff,"USBTUNER") )
                    {
                        char buff1[NOTIFY_FD_BUFFER_SIZE], buff2[NOTIFY_FD_BUFFER_SIZE];
                        int tempfd,count,tempfeindex;

                        sscanf(buff,"%s %s %d %d",buff1,buff2,&tempfd,&tempfeindex);

                        /*Total number of tuners is stored in the tempfe index so reducing the number by 1*/
                        tempfeindex -= 1;

                        /*TODO: Should look at the multi mode tuner handling*/
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        getTypeByFD(tempfd, &typeIndex, &type);
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                getTypeByFD(tempfd, &typeIndex, &type);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                        if ( 0 == strcmp(buff2,"ADD") )
                        {
                            pollfds[totalPollNumFds].fd = tempfd;
                            pollfds[totalPollNumFds].events = POLLPRI;
                            pollfds[totalPollNumFds].revents = 0;

                            /*TODO: Must handle for the multimode tuner handling*/
                            switch ( type )
                            {
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                               case SHIM_TERRESTRIAL_FE:
#else
                         case FRONTEND_TERRISTRIAL:
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                               {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Subscribing Terr FE Events "
                                    "on device %d, Typeindex %d fd[%d]", tempfeindex, typeIndex, gTERRFE[typeIndex].fd);


                                    if(xusb_tuner_subscribe_events(gTERRFE[typeIndex].fd,(XUSB_TUNER_EVENT_CARRIER_LOCKED |
                                        XUSB_TUNER_EVENT_CARRIER_UNLOCKED |
                                        XUSB_TUNER_EVENT_DEMOD_LOCKED |
                                        XUSB_TUNER_EVENT_DEMOD_UNLOCKED |
                                        XUSB_TUNER_EVENT_SYNC_LOCKED |
                                        XUSB_TUNER_EVENT_SYNC_UNLOCKED)) == -1 )
                                    {
                                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe Terrestrial USB Tuner Events on device %d", tempfeindex);
                                    }

                                   if (!terrpollfds)
                                       terrpollfds = &pollfds[totalPollNumFds];
                               }
                                break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                                default:
                                {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Invalid FE type for ADD");
                                }
                            }

                            ++totalPollNumFds;
                        }
                        else if (0 == strcmp(buff2,"REMOVE"))
                        {
                           int tempcount;

                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Removed device %d, Typeindex %d fd[%d]", tempfeindex, typeIndex, tempfd);
                            for ( count = 0;count < totalPollNumFds;++count)
                            {
                                if ( tempfd ==  pollfds[ count ].fd  )
                                {
                                     /*In case of multiple USB tuners*/
                                     for ( tempcount = count;tempcount <totalPollNumFds-1; ++tempcount)
                                     {
                                       pollfds[ tempcount ] = pollfds[ tempcount + 1];
                                     }
                                    --totalPollNumFds;
                                    break;
                                }
                            }
                        }

                        SHIM_IsMultiModeTuner(&isMultiModeTunerPresent);
                    }
              }
#endif /* SHIM_USB_TUNER_SUPPORT */


                if (TRUE == isMultiModeTunerPresent
                    && FALSE == pollfdsChangedForDualModeTuner
                    && (pollfds[0].revents == POLLIN) )
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"Data read-fifoFD[%d] :: %s",gtunerReadFifoFd, buff);
                    if (strcmp(buff,ACTIVATE_MULTI_MODE_TUNER) == 0)
                    {
                        pollfdsChangedForDualModeTuner = TRUE;
                        break;
                    }

                    memset(readMessage,0,sizeof(readMessage));

                    /* If we receive the "deactivate-FE" notification, before break from this inner loop we should read the event
                    and unsubscribe the registered events. For this "fd" is required along with notification message. */
                    sscanf(buff, "%d#%s %d",(int *) &readTunerFd, (char *)readMessage,(int *)&Ispluggable);

                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"fifoFD[%d] :: %s",readTunerFd, readMessage);

                    if (strcmp(readMessage,DEACTIVATE_MULTI_MODE_TUNER) == 0)
                    {
                       int events = 0, rval;

                        if ( !Ispluggable )
                        {
                        /* Get the events from the driver */
                        rval = TUNER_IOCTL (readTunerFd, TUNER_GET_EVENTS, &events);
                        if (rval == 0)
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, "TUNER_GET_EVENTS %s fd[%d] returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s)",
                                      TUNER_DEVICE_NAME, readTunerFd, events,
                                      ((events & TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                                      ((events & TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                                      ((events & TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                                      ((events & TUNER_EVENT_SCAN_LOCKED) ? "LOCKED" : "NOT LOCKED"));

                            if(TUNER_IOCTL (readTunerFd, TUNER_SUBSCRIBE_EVENTS,0) == -1)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe cable Tuner Events on device %d", frontend_index);
                            }
                        }
                        }
#ifdef SHIM_USB_TUNER_SUPPORT
                        else
                        {
                            /* Get the events from the driver */
                            rval = xusb_tuner_get_events(readTunerFd, &events);
                            if (rval == 0)
                            {
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, "TUNER_GET_EVENTS %s fd[%d] returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s)",
                                          TUNER_DEVICE_NAME, readTunerFd, events,
                                          ((events & XUSB_TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                                          ((events & XUSB_TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                                          ((events & XUSB_TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"));

                                if(xusb_tuner_subscribe_events(readTunerFd,0) == -1 )
                                {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Not able to subscribe Terrestrial USB Tuner Events on device %d", frontend_index);
                                }
                            }
                        }
#endif /* SHIM_USB_TUNER_SUPPORT */

                        pollfdsChangedForDualModeTuner = TRUE;
                        break;
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_WARNING,"Invalid Message! polling read-fifoFD[%d]",gtunerReadFifoFd);
                    }
                }

                for(frontend_index=0; frontend_index<totalPollNumFds; frontend_index++)
                {
                   TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"fd[%d] FE[%d] pollval[%d] (pollfds[%d].revents): %d",
                            pollfds[frontend_index].fd, frontend_index, pollval,frontend_index, pollfds[frontend_index].revents);

                    if ((pollfds[frontend_index].revents & POLLPRI) != 0)
                    {
                    /* single RF inlet support: Changed the API to get the frontend type by using fd instead of using frontend_index */
                        /* getTypeByIndex(frontend_index, &typeIndex, &type); */

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        getTypeByFD(pollfds[frontend_index].fd, &typeIndex, &type);
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                getTypeByFD(pollfds[frontend_index].fd, &typeIndex, &type);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                        switch(type)
                        {
#ifdef SAT_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                            case SHIM_SATELLITE_FE:
#else
                case FRONTEND_SATELLITE:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                                satEvent = TRUE;
                                break;
#endif
#ifdef CABLE_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                            case SHIM_CABLE_FE:
#else
                case FRONTEND_CABLE:
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                                cableEvent = TRUE;
                                break;
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                            case SHIM_TERRESTRIAL_FE:
#else
                case FRONTEND_TERRISTRIAL:
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                                terrEvent = TRUE;
                                break;
#endif
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                            case SHIM_INVALID_FE:
#else
                case FRONTEND_INVALID:
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                                InvalidType = TRUE;
                                break;

                            default:
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Type for the tuner: %d not found ",frontend_index);
                                break;
                        }

                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"fd[%d] FE[%d] satEvent[%d] cableEvent[%d] terrEvent[%d]",
                            pollfds[frontend_index].fd, frontend_index, satEvent, cableEvent,terrEvent);
                    }
                }
            }

            /* If we have not received the "deactivate-FE" notification from the caller task of HDIDeactivateRfFrontEndXt(),
            we should omit the call for XXXFrontEndHandle since it is invalid */
            if (InvalidType == TRUE)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Invalid FE Type for tuner device: %d ",frontend_index);

                break;
            }

#ifdef SAT_FRONTEND_SUPPORTED
            if (((pollval == 0) || satEvent) && satpollfds)
            {
                SatFrontEndHandle(satpollfds, pollval, (int*) &satPollTimeOut);
            }
#endif
#ifdef CABLE_FRONTEND_SUPPORTED
            if (((pollval == 0) || cableEvent) && cablepollfds )
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW,"pollval[%d] event[%d] cablePollTimeOut[%d] numCablePollFds[%d]",
                    pollval, pollfds[0].revents, cablePollTimeOut, numCablePollFds);

                CableFrontEndHandle(cablepollfds, pollval, (int*)  &cablePollTimeOut, numCablePollFds);
            }
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
            if (((pollval == 0) || terrEvent) && terrpollfds)
            {
                TerrFrontEndHandle(terrpollfds, pollval, (int*)  &terrPollTimeOut, taskWakenUp);
            }
#endif
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"cablePollTimeOut[%d] satPollTimeOut[%d] terrPollTimeOut[%d]\n",cablePollTimeOut, satPollTimeOut,terrPollTimeOut);

#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            if(typeMap[0].fd == -1)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH," Since tuner fd is invalid making infinite timeout  ");
                pollTimeout = -1;
                break;
            }
#else
    if(gTunerInfo[0].fd == -1)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH," Since tuner fd is invalid making infinite timeout  ");
                pollTimeout = -1;
                break;
            }
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif
            pollTimeout = (signed int)MIN_OF_THREE(cablePollTimeOut, satPollTimeOut,terrPollTimeOut);
        }  /* end of while(TRUE) */
    } /* end of while(1) */

    return;
}

#ifdef SHIM_CONFIG_LNB_OVERCURRENT
/******************************************************************************
 * Function:      LNBDeviceTask()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Monitors for LNB_EVENT_OVERCURRENT_OCCURRED
 ******************************************************************************/
void LNBDeviceTask(void *pdata)
{
    int lnb_index=0;
    int lnb_status=-1;
    int current_status=LNB_STATUS_NORMAL;
    int poll_rval = 0;
    int num_pollfds = 0;
    OS_STATUS os_status;

    HDI_PL_LNB_OVERCURRENT_STATUS lnb_overcurrent_status;

    struct pollfd pollfds[SHIM_CONFIG_NUM_LNB_DEVICES];

    for(lnb_index = 0; lnb_index<SHIM_CONFIG_NUM_LNB_DEVICES; lnb_index++)
    {
        if((gSATFE.lnbDevice[lnb_index].lnb_caps.features & LNB_FEATURE_OVERCURRENT) == LNB_FEATURE_OVERCURRENT)
        {
            if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_SUBSCRIBE_EVENTS, LNB_EVENT_OVERCURRENT_OCCURRED ) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_SUBSCRIBE_EVENTS returned error %d for LNB device %d",errno,lnb_index);
            }
            else
            {
                pollfds[lnb_index].fd = gSATFE.lnbDevice[lnb_index].fd;
                pollfds[lnb_index].events = POLLPRI;
                num_pollfds +=1;
            }
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_FEATURE_OVERCURRENT is not supported for LNB device %d",lnb_index);
        }
    }

    if (num_pollfds != 0)
    {
        while (TRUE)
        {
	/* In Videocon project when the LNB overcurrent event occurs, the application was unable to process the event because the LNB OC status event was being posted continuously, and the app task was not getting prioritized to display the OSD. Hence adding delay. */
#ifdef SHIM_CONFIG_LNB_OVERCURRENT_OSD_DISPLAY_NOTIFICATION
             OSTimeDly(1);
#endif
             poll_rval = poll(pollfds,num_pollfds,-1);

             if (poll_rval < 0)
             {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"LNBDeviceTask poll failed");
             }
             else if (poll_rval > 0)
             {
    /*
    As per the CDI Spec, LNB Controller hardware is required to report a consistant overcurrent condition. Hence this pole may be wokenup frequently.

    Case 1:Multiple tuners can be connected to a single LNB Device and multiple physical LNB's can connect to a single LNB Device
    Case 2: There could be more than one LNB Device connecting to different Tuners and physical LNB's
                    */
                for(lnb_index = 0; lnb_index < num_pollfds; lnb_index++)
                {
                    if (pollfds[lnb_index].revents == POLLPRI)
                    {
                        if (TUNER_IOCTL(pollfds[lnb_index].fd,LNB_GET_STATUS,&lnb_status) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_GET_STATUS returned error %d for LNB device %d",errno,lnb_index);
                        }
                        else
                        {
                            if (LNB_STATUS_OVERCURRENT == (lnb_status & LNB_STATUS_OVERCURRENT))
                            {
                                if (LNB_STATUS_NORMAL == current_status)
                                {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Processing status LNB_STATUS_OVERCURRENT");
                                    lnb_overcurrent_status.lnb_status = LNB_STATUS_OVERCURRENT;
                                    os_status = OSQPostToCore(HDI_EV_LNB_OVERCURRENT_EVENT, &lnb_overcurrent_status,sizeof(HDI_PL_LNB_OVERCURRENT_STATUS));

                                    if(os_status != OK)
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore Failed for LNB_STATUS_OVERCURRENT, errno = %d ",os_status);
                                    }
                                    else
                                    {
                                        current_status = LNB_STATUS_OVERCURRENT;
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSQPostToCore success for LNB_STATUS_OVERCURRENT");
                                    }
                                }
                                else
                                {
                                    /* No change in status, hence don't post to MW */
                                }
                            }
                            else
                            {
                                if (LNB_STATUS_OVERCURRENT == current_status)
                                {
                                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"Processing status LNB_STATUS_NORMAL");
                                    lnb_overcurrent_status.lnb_status = LNB_STATUS_NORMAL;
                                    os_status = OSQPostToCore(HDI_EV_LNB_OVERCURRENT_EVENT, &lnb_overcurrent_status,sizeof(HDI_PL_LNB_OVERCURRENT_STATUS));

                                    if(os_status != OK)
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore Failed for LNB_STATUS_NORMAL, errno = %d ",os_status);
                                    }
                                    else
                                    {
                                        current_status = LNB_STATUS_NORMAL;
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSQPostToCore success for LNB_STATUS_NORMAL");
                                    }
                                }
                                else
                                {
                                    /* No change in status, hence don't post to MW  */
                                }
                            }
                        }
                    }
                }
             }
        }
    }

}
#endif

/******************************************************************************
 * Function:      FrontEndInit()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Initialize the various front end devices and start the
 *                corresponding tasks.
 ******************************************************************************/
HDI_STATUS FrontEndInit(void)
{
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    int device_no = 0;
    char driver_path[NDS_MAX_DEV_LENGTH];
    uint32_t modes = 0;
    int failedTuner=0;
    int frontEndFD=0;
    UBYTE tmpFeIndex;
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    FRONTEND_CAPABILITIES capabilties_ex[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
    ULONG fe_types=0;
    uint16_t fe_index;
    int bitpos=1;
    uint32_t fe_mode[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
    int fe_modes=0;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#endif
    UBYTE os_err=OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Max TUNER-FEs[%d] Max IP FEs[%d]",
        SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS,
        SHIM_MAX_IP_FRONT_ENDS);

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)

   {
    for(tmpFeIndex = 0; tmpFeIndex < SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++tmpFeIndex)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        typeMap[tmpFeIndex].active_frontend_type    = SHIM_INVALID_FE;
        typeMap[tmpFeIndex].type                           = SHIM_INVALID_FE;
        typeMap[tmpFeIndex].isMultiModeTuner          = FALSE;
        typeMap[tmpFeIndex].indexWithinFEType        = 0;
        typeMap[tmpFeIndex].device_num                 = SHIM_INVALID_FE_INDEX;
        typeMap[tmpFeIndex].fd                              = -1;
        memset(typeMap[tmpFeIndex].devicename,'\0',NDS_MAX_DEV_LENGTH);

#else  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING   */

            gTunerInfo[tmpFeIndex].active_fe_type           = FRONTEND_INVALID;
            gTunerInfo[tmpFeIndex].fe_type                  = FRONTEND_INVALID;
            gTunerInfo[tmpFeIndex].isMultiModeTuner         = FALSE;
            gTunerInfo[tmpFeIndex].isInserted               = FALSE;
            gTunerInfo[tmpFeIndex].isInserted               = FALSE;
            gTunerInfo[tmpFeIndex].satFeIndex               = -1;
            gTunerInfo[tmpFeIndex].cableFeIndex             = -1;
            gTunerInfo[tmpFeIndex].TerrFeIndex              = -1;
            gTunerInfo[tmpFeIndex].phy_dev_no               = 0xff;
            gTunerInfo[tmpFeIndex].fd                       = -1;
            memset(gTunerInfo[tmpFeIndex].devicename,'\0',NDS_MAX_DEV_LENGTH);

#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING   */
    }
   }

    /* For all the front-end devices, open the device and get the supported modes */
    for(device_no = 0; device_no < SHIM_MAX_NUMBER_OF_HW_TUNERS; device_no++)
    {
        /* open the front end device */
        sprintf(driver_path, "%s%u", TUNER_DEVICE_NAME, device_no);
              frontEndFD = TUNER_OPEN(driver_path, O_RDWR);

        if (frontEndFD == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open the tuner %s. errno = %d",driver_path,errno);
            failedTuner++;
            continue;
        }
        else
        {

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            strcpy(typeMap[device_no].devicename,driver_path);
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            strcpy(gTunerInfo[device_no].devicename,driver_path);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully opened the tuner %s. fd = %d",driver_path,frontEndFD);
        }

        /* Get the modes, supported by the tuner */
        if(TUNER_IOCTL(frontEndFD, TUNER_GET_MODES, &modes ) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error in getting modes for tuner %s error=%d",driver_path,errno);
            TUNER_CLOSE(frontEndFD);/* Close the device and continue with the next front device open. */
            continue;
        }

        if( TRUE == SHIM_MapTunerInfo(frontEndFD, modes, device_no,gTotalTuners,driver_path,FALSE) )
        {
            ++gTotalTuners;
        }
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"****SHIM_CONFIG_DEMUX_CAPS_REFACTORING is supported****");
        fe_mode[device_no]=modes;
        /*
        if( TRUE == SHIM_MapTunerInfo(frontEndFD, modes, device_no,gTotalTuners,gTunerInfo[device_no].devicename,FALSE) )
        {
                  ++gTotalTuners;
        }*/

#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    }
    /*Updated only once for the Hard wired tuners*/
    gTotalHwTuners = gTotalTuners;

    //Create semaphore for tuners.
    if(g_SHIM_tuner_sem == NULL)
    {
        if(( g_SHIM_tuner_sem=OSSemCreate(1))==NULL)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for tuner");
            return NOT_OK;
        }
    }

    for(device_no = 0; device_no < SHIM_MAX_NUMBER_OF_HW_TUNERS; device_no++)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
         TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "deviceNo[%d] fd[%d] tunerMask[0x%x] isMultiMode[%d] active_fe[%d] indexFEType[0x%08x] devname[%s]",
            device_no, typeMap[device_no].fd,typeMap[device_no].type,typeMap[device_no].isMultiModeTuner,
            typeMap[device_no].active_frontend_type,typeMap[device_no].indexWithinFEType,typeMap[device_no].devicename);
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "deviceNo[%d] fd[%d] Fetype[0x%x] isMultiMode[%d] active_fe[%d]  devname[%s]",
            device_no, gTunerInfo[device_no].fd,gTunerInfo[device_no].fe_type,gTunerInfo[device_no].isMultiModeTuner,
            gTunerInfo[device_no].active_fe_type,gTunerInfo[device_no].devicename);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    }

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
            "sat tuners[%d] cable tuners[%d] terrestrial tuners[%d]",
            gTotalSatTuners,gTotalCableTuners,gTotalTerrestrialTuners);

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "num_Total_tuners = %d",gTotalTuners);

   if(!IsBoxWakupFromPstandbySuspend )
   {
    /* Inform core the number of frontend devices */
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    if(CORESetRfFrontEndsXt(gTotalSatTuners,gTotalCableTuners,gTotalTerrestrialTuners,0,0) != OK)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetRfFrontEndsXt returned error");
    }
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    }
#ifdef CABLE_FRONTEND_SUPPORTED
if (SHIMConfigureCableFe() == NOT_OK)
    return NOT_OK;
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef SAT_FRONTEND_SUPPORTED
/* Open the LNB devices and initialize the data structures */
SHIMInitializeLNBDevices();
if (SHIMConfigureSatFe() == NOT_OK)
    return NOT_OK;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
if (SHIMConfigureTerrFe() == NOT_OK)
    return NOT_OK;
#endif  /*TERRESTRIAL_FRONTEND_SUPPORTED*/

#endif /* defined(CABLE_FRONTEND_SUPPORTED) || defined(SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)*/

#ifdef IP_FRONTEND_SUPPORTED
if(IPFEInit()!= OK)
{
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEInit returned failure ");
    return NOT_OK;
}
#endif  /*IP_FRONTEND_SUPPORTED*/
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        for(device_no=0;device_no<SHIM_MAX_NUMBER_OF_HW_TUNERS;device_no++)
        {
            capabilties_ex[device_no].numOfCaps = SHIM_GetNumCaps(fe_mode[device_no]);
            capabilties_ex[device_no].fe_types=gTunerInfo[device_no].fe_type;
            fe_types = gTunerInfo[device_no].fe_type;
            capabilties_ex[device_no].device_no = device_no;
            capabilties_ex[device_no].pTunerCaps = malloc((capabilties_ex[device_no].numOfCaps)*sizeof(RF_FE_CAPS));
            memset(capabilties_ex[device_no].pTunerCaps,0,((capabilties_ex[device_no].numOfCaps)*sizeof(RF_FE_CAPS)));
            fe_modes = fe_mode[device_no];
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Tuner device no= %d",device_no);
            for(fe_index=0;fe_index<capabilties_ex[device_no].numOfCaps;fe_index++)
            {
                bitpos =1;

       /*         switch(( capabilties_ex[device_no].fe_types)&bit_fe_type)
                {
                    case FRONTEND_SATELLITE:
                        capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_SATELLITE;

                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FE_TYPES= %d, FE_INDEX is %d",capabilties_ex[device_no].pTunerCaps[fe_index].fe_type,fe_index);
                    break;

                    case FRONTEND_CABLE:

                        capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_CABLE;
                    break;

                    case FRONTEND_TERRISTRIAL:

                        capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_TERRISTRIAL;
                    break;

                    default:

                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "case:default ->FE_TYPES= %d, FE_INDEX is %d",capabilties_ex[device_no].pTunerCaps[fe_index].fe_type,fe_index);
                    break;
                }*/
        do
            {
                if(fe_types&FRONTEND_SATELLITE)
                {
                    capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_SATELLITE;
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FE_TYPES= %d, FE_INDEX is %d",capabilties_ex[device_no].pTunerCaps[fe_index].fe_type,fe_index);
                    fe_types = fe_types & (~(FRONTEND_SATELLITE));
                    break;
                }
                else if(fe_types&FRONTEND_CABLE)
                {
                    capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_CABLE;
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FE_TYPES= %d, FE_INDEX is %d",capabilties_ex[device_no].pTunerCaps[fe_index].fe_type,fe_index);
                    fe_types = fe_types & (~(FRONTEND_CABLE));
                    break;

                }
                else if(fe_types &FRONTEND_TERRISTRIAL)
                {
                    capabilties_ex[device_no].pTunerCaps[fe_index].fe_type= FRONTEND_TERRISTRIAL;
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FE_TYPES= %d, FE_INDEX is %d",capabilties_ex[device_no].pTunerCaps[fe_index].fe_type,fe_index);
                    fe_types = fe_types & (~(FRONTEND_TERRISTRIAL));
                                break;

                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FRONTEND TYPE is not  Satellite, Cable or Terrestrial");
                    break;
                }
        }while(0);
                while(fe_modes)
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, " capabilties_ex[device_no].fe_types = %d", capabilties_ex[device_no].fe_types);
                    if(capabilties_ex[device_no].pTunerCaps[fe_index].fe_type ==FRONTEND_SATELLITE )
                    {

#ifdef SAT_FRONTEND_SUPPORTED
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FRONTEND_SATELLITE capabilities");
                        int dev_no = gTunerInfo[device_no].satFeIndex;
                        switch(fe_modes&bitpos)
                        {

                            case TUNER_MODE_SAT_DVB_S:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mode = SATELLITE_DVB_S;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency  = gSATFE.TunerDevice[dev_no].dvbs_tuner_caps.u.DVBS.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency  = gSATFE.TunerDevice[dev_no].dvbs_tuner_caps.u.DVBS.frequencyMin;
                                if((gSATFE.lnbDevice[ gSATFE.TunerDevice[dev_no].lnb_connection_id].lnb_caps.voltages & LNB_VOLTAGE_13V)||(gSATFE.lnbDevice[ gSATFE.TunerDevice[dev_no].lnb_connection_id].lnb_caps.voltages & LNB_VOLTAGE_18V))
                                {
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbVoltage=TRUE;
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbCurrent=FALSE;
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbPulse = FALSE;
                                }

                            break;
                            case TUNER_MODE_SAT_DVB_S2:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mode = SATELLITE_DVB_S2;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency =gSATFE.TunerDevice[dev_no].dvbs2_tuner_caps.u.DVBS2.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency=gSATFE.TunerDevice[dev_no].dvbs2_tuner_caps.u.DVBS2.frequencyMin;

                                if((gSATFE.lnbDevice[ gSATFE.TunerDevice[dev_no].lnb_connection_id].lnb_caps.voltages & LNB_VOLTAGE_13V)||(gSATFE.lnbDevice[ gSATFE.TunerDevice[dev_no].lnb_connection_id].lnb_caps.voltages & LNB_VOLTAGE_18V))
                                {
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbVoltage=TRUE;
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbCurrent=FALSE;
                                    capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.bLnbPulse = FALSE;
                                }

                                capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.rolloff = gSATFE.TunerDevice[dev_no].dvbs_tuner_caps.u.DVBS2.rollOff;
                            break;
#ifdef SHIM_CONFIG_ABS_SUPPORT
                        case TUNER_MODE_ABS_S:

                       capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mode = SATELLITE_ABS_S;
                       capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency =gSATFE.TunerDevice[dev_no].abss_tuner_caps.frequencyMax;
                       capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency=gSATFE.TunerDevice[dev_no].abss_tuner_caps.frequencyMin;
                            break;
#endif  /*SHIM_CONFIG_ABS_SUPPORT*/

                            default:
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "FRONTEND_SATELLITE MODE UNKNOWN[%d] ",(fe_modes&bitpos));
                            break;
                        }
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "SatCaps Mode = %d",capabilties_ex[device_no].pTunerCaps[fe_index].u.satCaps.mode);
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Minimum  Frequency is [%d], Maximum Frequency is [%d]", capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency, capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency);
#endif   /*SAT_FRONTEND_SUPPORTED*/

                    }
                    if(capabilties_ex[device_no].pTunerCaps[fe_index].fe_type ==FRONTEND_CABLE)
                    {

#ifdef CABLE_FRONTEND_SUPPORTED
                            int dev_no = gTunerInfo[device_no].cableFeIndex;
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FRONTEND_CABLE capabilities");
                        switch(fe_modes&bitpos)
                        {

                            case TUNER_MODE_CAB_ANNEX_A:
                            capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.mode = CABLE_ANNEX_A;
                            capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMax;
                            capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMin;
                            break;

                            case TUNER_MODE_CAB_ANNEX_B:
                            capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.mode = CABLE_ANNEX_B;
                            capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMax;
                            capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMin;
                            break;

                            case TUNER_MODE_CAB_ANNEX_C:
                            capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.mode = CABLE_ANNEX_C;
                            capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMax;
                            capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMin;
                            break;

                            case TUNER_MODE_CAB_ANNEX_D:
                            capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.mode = CABLE_ANNEX_D;
                            capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMax;
                            capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gCABLEFE[dev_no].tuner_caps.u.cable.frequencyMin;
                            break;

                            default:

                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "FRONTEND_CABLE MODE UNKNOWN[%d] ",(fe_modes&bitpos));
                            break;
                        }
                        capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.supported_qam_bitmap = SHIMCdi2hdi_mod_conversion(gCABLEFE[dev_no].tuner_caps.u.cable.modulations.qam);
             TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CableCaps Mode = %d",capabilties_ex[device_no].pTunerCaps[fe_index].u.cableCaps.mode);
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Minimum  Frequency is [%d], Maximum Frequency is [%d]", capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency, capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency);
#endif   /*CABLE_FRONTEND_SUPPORTED*/


                    }

                    if(capabilties_ex[device_no].pTunerCaps[fe_index].fe_type ==FRONTEND_TERRISTRIAL)
                    {

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
                int dev_no = gTunerInfo[device_no].TerrFeIndex;
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "FRONTEND_TERRISTRIAL capabilities");
                        switch(fe_modes&bitpos)
                        {

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                            case TUNER_MODE_TER_DVB_T2:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.terrCaps.mode =TERR_DVB_T2;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gTERRFE[dev_no].capsDVBT2.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gTERRFE[dev_no].capsDVBT2.frequencyMin;
                            break;
#endif  /*SHIM_CONFIG_TERRESTRIAL_DVBT2*/
                            case TUNER_MODE_TER_DVB_T:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.terrCaps.mode= TERR_DVB_T;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gTERRFE[dev_no].tuner_caps.u.DVBT.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gTERRFE[dev_no].tuner_caps.u.DVBT.frequencyMin;
                            break;
                            case TUNER_MODE_TER_ATSC:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.terrCaps.mode= TERR_ATSC;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gTERRFE[dev_no].tuner_caps.u.ATSC.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gTERRFE[dev_no].tuner_caps.u.ATSC.frequencyMin;
                            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                            case TUNER_MODE_TER_ISDB_T:
                                capabilties_ex[device_no].pTunerCaps[fe_index].u.terrCaps.mode= TERR_ISDB_T;
                                capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency = gTERRFE[dev_no].capsISDBT.frequencyMax;
                                capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency = gTERRFE[dev_no].capsISDBT.frequencyMin;
                            break;

#endif  /*SHIM_CONFIG_TERRESTRIAL_ISDBT*/

                            default:
                                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "FRONTEND_TERRISTRIAL MODE UNKNOWN[%d] ",(fe_modes&bitpos));
                            break;
                        }

            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "TerrCaps Mode = %d",capabilties_ex[device_no].pTunerCaps[fe_index].u.terrCaps.mode);
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Minimum  Frequency is [%d], Maximum Frequency is [%d]",capabilties_ex[device_no].pTunerCaps[fe_index].min_frequency, capabilties_ex[device_no].pTunerCaps[fe_index].max_frequency);
#endif /*TERRESTRIAL_FRONTEND_SUPPORTED*/
                    }
                    fe_modes = fe_modes & (~(bitpos));
                    bitpos =  bitpos << 1;
                }
            }
        }
        CORESetRfFrontendCapabilities(device_no, capabilties_ex);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif


/* The below call shall be avoided and a HDI API is available */
#ifndef SHIM_IP_REFACTORING
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    if( OK!= CORESetMemoryFrontEndsXt(MAX_NO_MEMORYFRONTEND_DEVICES) )
    {
      TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set number of memory frontends to CORE");
    }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))*/
#endif

#ifdef ETH_STATUS_NOTIFICATION
      EtherInit();
#endif

#if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION)
    /* Create a thread to monitor IP front end events */
    if((os_err = (UBYTE)OSAddTask(IPFrontEndTask, IP_FE_PRIORITY, TaskIPFeStack, IP_FE_STACK_SIZE)) != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not create IPFrontEndTask. errno = %d",os_err);
        return NOT_OK;
    }
#endif /* IP_FRONTEND_SUPPORTED || ETH_STATUS_NOTIFICATION */

#ifdef SHIM_CONFIG_LNB_OVERCURRENT
/* Create a thread to monitor LNB overcurrent */
if((os_err = (UBYTE)OSAddTask(LNBDeviceTask, SAT_FE_PRIORITY, LNBTaskStack, SAT_FE_STACK_SIZE)) != OS_NO_ERR)
{
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not create IPFrontEndTask. errno = %d",os_err);
    return NOT_OK;
}
#endif

#if SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES

      SHIMInitializeMemoryFe();

#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */
    if(!IsBoxWakupFromPstandbySuspend )
    {
#if  defined(SAT_FRONTEND_SUPPORTED)|| defined(CABLE_FRONTEND_SUPPORTED)|| defined(TERRESTRIAL_FRONTEND_SUPPORTED)
    /* Create a task to monitor satellite front end events */
    if((os_err = (UBYTE)OSAddTask(CreateHybridFrontEndTask, HYBRID_FE_PRIORITY, TaskFeStack, HYBRID_FE_STACK_SIZE)) != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not create SHIMSatFrontEndTask. errno = %d",os_err);
        return NOT_OK;
    }
#endif /* SAT_FRONTEND_SUPPORTED|| CABLE_FRONTEND_SUPPORTED|| TERRESTRIAL_FRONTEND_SUPPORTED */
    }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    else
    {
           char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
        strcpy(buffer,SHIM_POLL_RE_START);
        write(gtunerWriteFifoFd,buffer,strlen(buffer));
    }
#endif /* SAT_FRONTEND_SUPPORTED|| CABLE_FRONTEND_SUPPORTED|| TERRESTRIAL_FRONTEND_SUPPORTED */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");
    return OK;
}

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
/******************************************************************************
 * Function:      SHIMCloseTunerDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Tuner device.
 ******************************************************************************/
HDI_STATUS SHIMCloseTunerDevice(void)
{

    HDI_STATUS usRetVal=OK;
    int i;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
    int iRetVal = -1;
#ifdef    SHIM_CONFIG_POWER_HELPER_SUPPORT
    UBYTE err;
#endif /*SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT*/
    strcpy(buffer,SHIM_POLL_SUSPEND);
    iRetVal = write(gtunerWriteFifoFd,buffer,strlen(buffer));
#ifdef  SHIM_CONFIG_POWER_HELPER_SUPPORT
       OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
       if(err!=OS_NO_ERR)
      {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
        return NOT_OK;
       }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

    for(i = 0; i < gTotalTuners; ++i)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
#ifdef SAT_FRONTEND_SUPPORTED
       if (typeMap[i].type == SHIM_SATELLITE_FE)
       {
        gSATFE.TunerDevice[i].lnb_connection_id = -1;
        gSATFE.TunerDevice[i].in_use = FALSE;
        gSATFE.TunerDevice[i].lock_requested = FALSE;
        gSATFE.TunerDevice[i].lock_status = SAT_FRONT_END_NOT_LOCKED;
        gSATFE.TunerDevice[i].ConfiguredMode = 0;
        gSATFE.TunerDevice[i].num_shares = 0;
       }
#endif /* SAT_FRONTEND_SUPPORTED */

        usRetVal = TUNER_CLOSE(typeMap[i].fd);
        if(usRetVal != 0)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close TUNER Device ");
            usRetVal = NOT_OK;

        }
        else
        {
            typeMap[i].fd = -1;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED TUNER Device Successfully");
        }
#else
    #ifdef SAT_FRONTEND_SUPPORTED
       if (gTunerInfo[i].fe_type== FRONTEND_SATELLITE)
       {
        gSATFE.TunerDevice[i].lnb_connection_id = -1;
       }
#endif /* SAT_FRONTEND_SUPPORTED */
        usRetVal = TUNER_CLOSE(gTunerInfo[i].fd);
        if(usRetVal != 0)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close TUNER Device ");
            usRetVal = NOT_OK;
        }
        else
        {
            gTunerInfo[i].fd = -1;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED TUNER Device Successfully");
        }
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    }
    gTotalTuners = 0;
    gTotalSatTuners = 0;
    gTotalCableTuners = 0;
    gTotalTerrestrialTuners = 0;
    gTotalHwTuners = 0;
    return usRetVal;
}
#endif

/******************************************************************************
 * Function:      HDIActivateRfFrontEndXt()
 * Inputs:        - xconnection  = connection handle
 *                - front_end    = front end type
 *                - device_no    = device id
 * Ouputs:        HDI_STATUS
 *                - return FEATURE_NOT_SUPPORTED if only one front end is provided.
 *                - return HARWARE_RESTRICTION if the requested one is not supported.
 * Returns:       None
 * Description:   Store the XConnection and activate the device.
 ******************************************************************************/
HDI_STATUS HDIActivateRfFrontEndXt(XCONNECTION xconnection,
        RF_FRONT_ENDS front_end,
        DEVICE_NO device_no)
{
    HDI_STATUS retval = NOT_OK;

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    UBYTE os_err=OS_NO_ERR;
#endif

#ifdef SAT_FRONTEND_SUPPORTED
    HDI_PL_SAT_FRONT_END_LOCKED_XT  pSatLocked;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pSatNotLocked;
    ULONG timeDiff=0;
#endif

#ifdef CABLE_FRONTEND_SUPPORTED
    HDI_PL_CABLE_FRONT_END_LOCKED_XT  pCableLocked;
    HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT  pCableNotLocked;
#endif

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT pTerrLocked;
    HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT pTerrNotLocked;
#endif
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        int dev_no=device_no;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
#endif

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection  :%d, Frontend  :%d, DeviceNo :%d",xconnection,front_end,device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return HARDWARE_RESTRICTION */
    if(front_end == CABLE)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Request for CABLE frontend when cable frontend is not supported");
        return HARDWARE_RESTRICTION;
    }
#endif

#ifndef SAT_FRONTEND_SUPPORTED
    /* If satellite front-end is not defined, return HARDWARE_RESTRICTION */
    if( front_end == SATELLITE )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Request for SATELLITE frontend when SATELLITE frontend is not supported");
        return HARDWARE_RESTRICTION;
    }
#endif

#ifndef TERRESTRIAL_FRONTEND_SUPPORTED
    if( front_end == TERRESTRIAL )
    {
        /* Currently terrestrial front-end is not supported, return HARDWARE_RESTRICTION */
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Currently there is no support for TERRESTRIAL frontend");
        return HARDWARE_RESTRICTION;
    }
#endif

    if (FALSE == SHIM_IsDeviceInserted(device_no, front_end))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

#ifdef SAT_FRONTEND_SUPPORTED
    if(front_end == SATELLITE)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if ((typeMap[device_no].isMultiModeTuner == TRUE)
            && (typeMap[device_no].active_frontend_type != SHIM_SATELLITE_FE)
            && (typeMap[device_no].active_frontend_type != SHIM_INVALID_FE))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
            return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#else
        if((gTunerInfo[device_no].isMultiModeTuner==TRUE)&&(gTunerInfo[device_no].active_fe_type!=FRONTEND_SATELLITE)&&
            (gTunerInfo[device_no].active_fe_type!=FRONTEND_INVALID))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
                    return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        /* Verify if a valid device has been passed */
        if(device_no >= (DEVICE_NO)gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument ",device_no);
            return PARAMETER_ERROR;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if (OS_NO_ERR != os_err)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            /* Check whether satellite tuner is in use, if it is then activate it by storing the xconn.*/
            if (gSATFE.TunerDevice[device_no].in_use)
            {
                if(gSATFE.TunerDevice[device_no].num_shares >= MAX_TUNER_XCONNECTIONS)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat-FE device %d already has max xconnections assigned",device_no);
                    retval = MAX_XCONNECTIONS_ASSIGNED;
                }
                else
                {
                    /* For the satellite device number, store the corresponding xconnection */
                    gSATFE.TunerDevice[device_no].xconnection[gSATFE.TunerDevice[device_no].num_shares++]=xconnection;
                    /* For notifing the core about signal locked/unlocked events */
                    if (gSATFE.TunerDevice[device_no].lock_status == SAT_FRONT_END_LOCKED
#ifdef SHIM_GENIE_TOOL_SUPPORT
                        && isgenie_RF_CONNECT
#endif
                       )
                    {
                        pSatLocked.xconnection = xconnection;
                        pSatLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, xconnection);
                        pSatLocked.locked_rate = gSATFE.TunerDevice[device_no].rate.rate_params_index;
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
        timeDiff = (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
        timeDiff = (time(NULL) - gSATFE.TunerDevice[device_no].requestTime);
#endif
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"timeDiff[%lu] Posting FRONT_END_LOCKED for %s%d to CORE ",
                        timeDiff, TUNER_DEVICE_NAME, device_no);

                SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pSatLocked,
                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                    }
                    else
                    {
                        /* since the requested tuner is already in a process locking the signal,
                          when we get another request for the same shared tuner then
                          we should ignore coming request. Locked or not locked is notified
                          along with shared tuner*/
                        if ((gSATFE.TunerDevice[device_no].lock_requested == TRUE)
                            && (gSATFE.TunerDevice[device_no].num_shares > 1))
                        {
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Delaying the lock for xconn ",
                                    xconnection);
                        }
                        else
                        {
                            pSatNotLocked.xconnection = xconnection;
                            pSatNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, xconnection);
                            pSatNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
                           timeDiff = (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
                           timeDiff = (time(NULL) - gSATFE.TunerDevice[device_no].requestTime);
#endif
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"timeDiff[%lu] Posting FRONT_END_NOT_LOCKED for %s%d to CORE ",
                                    timeDiff, TUNER_DEVICE_NAME, device_no);

                            SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pSatNotLocked,
                                          (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
                        }
                    }
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = Sat-FE Tuner device %d is active. Corresponding xconnection = %d",device_no,xconnection);
                    retval = OK;
                }
            }
            else
            {
                /* Device was not activated earlier, activate it now and copy the corresponding XConn */
                gSATFE.TunerDevice[device_no].in_use = TRUE;

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
                gSATFE.TunerDevice[device_no].requestTimeInMSec =  TUNER_POLL_INFINITE_TIMEOUT;
#else
                gSATFE.TunerDevice[device_no].requestTime = (time_t)-1;
#endif

                gSATFE.TunerDevice[device_no].xconnection[gSATFE.TunerDevice[device_no].num_shares++] = xconnection;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = Sat-FE Tuner device %d is now activated. Corresponding xconnection = %d",device_no,xconnection);
                retval = OK;
            }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
    if(gTunerInfo[device_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                typeMap[device_no].active_frontend_type = SHIM_SATELLITE_FE;
#else
        gTunerInfo[device_no].active_fe_type = FRONTEND_SATELLITE;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                memset(buffer,0,sizeof(buffer));
                strncpy(buffer,ACTIVATE_MULTI_MODE_TUNER,sizeof(buffer));

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before activate tuner_sync_sem-Sat device %d write-fifoFD[%d]", device_no, gtunerWriteFifoFd);

                /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat-FE OSSemPend failure %d",os_err);
                    retval= NOT_OK;
                }

                write(gtunerWriteFifoFd,buffer,strlen(buffer));

                OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                if( OS_NO_ERR != os_err )
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                    retval=NOT_OK;
                }

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after activate tuner_sync_sem -Sat device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
        }
             else
            {
                    /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat-FE OSSemPend failure %d",os_err);
                    retval= NOT_OK;
                }
            }
        }
    }
#endif /*SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    if(front_end == CABLE)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if ((typeMap[device_no].isMultiModeTuner == TRUE)
            && (typeMap[device_no].active_frontend_type != SHIM_CABLE_FE)
            && (typeMap[device_no].active_frontend_type != SHIM_INVALID_FE))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
            return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#else
        if((gTunerInfo[device_no].isMultiModeTuner==TRUE)&&(gTunerInfo[device_no].active_fe_type!=FRONTEND_CABLE)&&
            (gTunerInfo[device_no].active_fe_type!=FRONTEND_INVALID))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
                    return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

         TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CABLE FE Xconnection  :%d, DeviceNo :%d",xconnection,device_no);

        /* Verify if a valid device has been passed */
        if(device_no >= (DEVICE_NO)gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument ",device_no);
            return PARAMETER_ERROR;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            /* Check whether cable tuner is in use if it is then activate by storing the XConn.*/
            if(gCABLEFE[device_no].in_use)
            {
                if(gCABLEFE[device_no].num_shares >= MAX_TUNER_XCONNECTIONS)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"cable-FE device %d already has max xconnections assigned",device_no);
                    retval = MAX_XCONNECTIONS_ASSIGNED;
                }
                else
                {
                    gCABLEFE[device_no].xconnection[gCABLEFE[device_no].num_shares++] = xconnection;
                    /* For notifing the core about cable locked/unlocked events */


                    if (gCABLEFE[device_no].lock_status == CABLE_FRONT_END_LOCKED
#ifdef SHIM_GENIE_TOOL_SUPPORT
                        && isgenie_RF_CONNECT
#endif
                       )
                    {
                        pCableLocked.xconnection = xconnection;
                        SHIM_TunerOSQPostToCore(HDI_EV_CABLE_FRONT_END_LOCKED_XT, &pCableLocked,
                                  (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_LOCKED_XT));
                    }
                    else
                    {
                        pCableNotLocked.xconnection = xconnection;
                        SHIM_TunerOSQPostToCore(HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT, &pCableNotLocked,
                                  (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT));
                    }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = cable-FE Tuner device %d is active. Corresponding xconnection = %d",device_no,xconnection);
                    retval = OK;
                }
            }
            else
            {
                /* Device was not activated earlier, activate it now and copy the corresponding XConn */
                gCABLEFE[device_no].in_use = TRUE;
                gCABLEFE[device_no].xconnection[gCABLEFE[device_no].num_shares++] = xconnection;

           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = cable-FE Tuner device %d is now activated. Corresponding xconnection = %d",device_no,xconnection);
                retval = OK;
            }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

            if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
    if(gTunerInfo[device_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                typeMap[device_no].active_frontend_type = SHIM_CABLE_FE;
#else
    gTunerInfo[device_no].active_fe_type = FRONTEND_CABLE;
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                memset(buffer,0,sizeof(buffer));
                strncpy(buffer,ACTIVATE_MULTI_MODE_TUNER,sizeof(buffer));

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before activate tuner_sync_sem-CABLE device %d write-fifoFD[%d]", device_no, gtunerWriteFifoFd);

                /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                    retval= NOT_OK;
                }

                write(gtunerWriteFifoFd,buffer,strlen(buffer));

                OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                if( OS_NO_ERR != os_err )
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                    retval=NOT_OK;
                }
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after activate tuner_sync_sem-CABLE device %d write-fifoFD[%d]", device_no, gtunerWriteFifoFd);
        }
            else
            {
                /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                    retval= NOT_OK;
                }
            }
        }
    }
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    if(front_end == TERRESTRIAL)
    {
        if(device_no >= (DEVICE_NO)gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE device %d not exist.", (int)device_no);
            return PARAMETER_ERROR;
        }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

        if ((typeMap[device_no].isMultiModeTuner == TRUE)
            && (typeMap[device_no].active_frontend_type != SHIM_TERRESTRIAL_FE)
            && (typeMap[device_no].active_frontend_type != SHIM_INVALID_FE))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
            return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#else
        if((gTunerInfo[device_no].isMultiModeTuner==TRUE)&&(gTunerInfo[device_no].active_fe_type!=FRONTEND_TERRISTRIAL)&&
            (gTunerInfo[device_no].active_fe_type!=FRONTEND_INVALID))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other FE is in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
                    return HARDWARE_RESTRICTION; /* CORE is expecting this error for CJH project */
        }
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TERRESTRIAL FE Xconnection  :%d, DeviceNo :%d",xconnection,device_no);

        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            /* Check whether terrestrial tuner is in use if it is then activate.*/
            if(gTERRFE[device_no].in_use)
            {
                if(gTERRFE[device_no].num_shares >= MAX_TUNER_XCONNECTIONS)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE device %d already fully used", (int)device_no);
                retval = MAX_XCONNECTIONS_ASSIGNED;
                }
                else
                {
                    gTERRFE[device_no].xconnection[gTERRFE[device_no].num_shares++] = xconnection;

                    /*Same dummy xconnection is shared among all xconnections for USB TUNER as of now,
                     *but if different dummy xconnection is needed than SHIM_GetFreeDummyXconnetion should be used below
                     * also if HDI2MSOpenItem has to be called for each xconnection than it has to be handled below as per the requirement
                     */
#ifdef SHIM_USB_TUNER_SUPPORT
                    gTERRFE[device_no].dummy_xconnection[gTERRFE[device_no].num_shares - 1] = gTERRFE[device_no].dummy_xconnection[0];
#endif /* SHIM_USB_TUNER_SUPPORT */
                    /* For notifing the core about cable locked/unlocked events */
                    if (gTERRFE[device_no].lock_status == DIGITAL_FRONT_END_LOCKED
#ifdef SHIM_GENIE_TOOL_SUPPORT
                        && isgenie_RF_CONNECT
#endif
                        )
                    {
                        pTerrLocked.xconnection = xconnection;
                        pTerrLocked.tag = gTERRFE[device_no].tag;
                        SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pTerrLocked,
                                  (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                    }
                    else
                    {
                        pTerrNotLocked.xconnection = xconnection;
                        pTerrNotLocked.tag = gTERRFE[device_no].tag;
                        SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT, &pTerrNotLocked,
                                  (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT));
                    }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = Terrestrial-FE device %d is active. Corresponding xconnection = %d",device_no,xconnection);

                    retval = OK;
                }
            }
            else
            {
                gTERRFE[device_no].in_use = TRUE;
                gTERRFE[device_no].xconnection[gTERRFE[device_no].num_shares++] = xconnection;
                retval = OK;

                 /*Only one xconnection for MS is needed to initiated pump the data to the tschannel */
#ifdef SHIM_USB_TUNER_SUPPORT
                if ( TRUE == gTERRFE[device_no].bIsPluggable )
                {
                    SHIM_HDI2MS_OPEN_PARAMS open_params;

                    open_params.conn_type = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;


                     gTERRFE[device_no].dummy_xconnection[gTERRFE[device_no].num_shares -1] = SHIM_GetFreeDummyXconnetion();

                        retval = HDI2MSOpenItem(gTERRFE[device_no].dummy_xconnection[gTERRFE[device_no].num_shares -1], open_params, NULL);

                        if ( OK != retval )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSOpenItem failed for conn type :%d",open_params.conn_type);
                        }

                }
#endif /* SHIM_USB_TUNER_SUPPORT */

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"active_frontend_type = Terrestrial-FE device %d is now Activated", (int)device_no);

            }

 #ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
    if(gTunerInfo[device_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                typeMap[device_no].active_frontend_type = SHIM_TERRESTRIAL_FE;
#else
    gTunerInfo[device_no].active_fe_type = FRONTEND_TERRISTRIAL;
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                memset(buffer,0,sizeof(buffer));
                strncpy(buffer,ACTIVATE_MULTI_MODE_TUNER,sizeof(buffer));

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before activate tuner_sync_sem -TERR device %d write-fifoFD[%d]", device_no, gtunerWriteFifoFd);

                os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);

                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
                    retval= NOT_OK;
                }

                write(gtunerWriteFifoFd,buffer,strlen(buffer));

                OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                if( OS_NO_ERR != os_err )
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                    retval=NOT_OK;
                }

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after activate tuner_sync_sem-TERR device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
        }
             else
            {
                os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);

                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
                    retval= NOT_OK;
                }
            }
        }
    }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef IP_FRONTEND_SUPPORTED
                if(front_end == IP)
                {
                              retval = HDISHIM_ActivateIPFrontEnd(xconnection,device_no);
                }
#endif /* IP_FRONTEND_SUPPORTED */

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
               if(front_end == MEMORY)
               {
                    /* Verify if a valid device has been passed */
                    if(device_no >= SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES)
                    {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument ",device_no);
                            return PARAMETER_ERROR;
                    }

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Entered Memory FE case");
                    if(MemoryFEDevice[device_no].in_use)
                    {
                             if(MemoryFEDevice[device_no].num_shares >= MAX_TUNER_XCONNECTIONS)
                             {
                                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Memory-FE device %d already fully used", (int)device_no);
                                     retval = MAX_XCONNECTIONS_ASSIGNED;
                             }
                             else
                             {
                                     MemoryFEDevice[device_no].xconnection[MemoryFEDevice[device_no].num_shares++] = xconnection;
                                     retval = OK;
                              }
                    }
                   else
                   {
                               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Activating the Memory FE ");

                               MemoryFEDevice[device_no].in_use = TRUE;
                               MemoryFEDevice[device_no].xconnection[MemoryFEDevice[device_no].num_shares++] = xconnection;
                               MemoryFEDevice[device_no].dummy_xconnection = SHIM_GetFreeDummyXconnetion();
                               retval = OK;
                   }
               }
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",retval);
    return retval;
}

/******************************************************************************
 * Function:      HDIDeactivateRfFrontEndXt()
 * Inputs:        - xconnection  = connection handle
 *                - front_end    = front end type
 *                - device_no    = device id
 * Ouputs:        HDI_STATUS
 *                - return FEATURE_NOT_SUPPORTED if only one front end is provided.
 *                - return HARWARE_RESTRICTION if the requested one is not supported.
 * Returns:       None
 * Description:   Remove the xconnection from the tuner device.
 ******************************************************************************/
HDI_STATUS HDIDeactivateRfFrontEndXt(XCONNECTION xconnection,
        RF_FRONT_ENDS front_end,
        DEVICE_NO device_no)
{

   return SHIMDeactivateRfFrontEndXt(xconnection,front_end,device_no);
}

/******************************************************************************
 * Function:      HDIGetRfSignalStrengthXt()
 * Inputs:        - front_end    = front end type
 *                - device_no    = device id
 * Outputs:       signal_strength_p
 * Returns:        HDI_STATUS
 * Description:   Get the current signal strength of the frontend device
 ******************************************************************************/
HDI_STATUS HDIGetRfSignalStrengthXt(RF_FRONT_ENDS front_end,
                                                                                DEVICE_NO device_no,
                                                                                UBYTE *signal_strength_p)
{
    TunerStatus tuner_status;
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerStatus xusbtunerstatus;
#endif /* SHIM_USB_TUNER_SUPPORT */
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    UBYTE os_err=OS_NO_ERR;
#endif
    HDI_STATUS status = OK;
#ifdef SAT_FRONTEND_SUPPORTED
    UBYTE   strength_range;
    UBYTE   strength_offset;
#endif


#ifdef SHIM_CONFIG_ABS_SUPPORT
        TunerStatusABSS tunerstatus_abss;
#endif
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    int dev_no=device_no;
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," Frontend %d, Device no %d",front_end,device_no);

    if (FALSE == SHIM_IsDeviceInserted(device_no, front_end))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    memset(&tuner_status,0,sizeof(tuner_status));

#ifdef SHIM_CONFIG_ABS_SUPPORT
    tuner_status.u.reserved = &tunerstatus_abss;
#endif

    /* Verify the input parameters */
    if(signal_strength_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");
        return PARAMETER_ERROR;
    }

#ifdef SAT_FRONTEND_SUPPORTED
    if(front_end == SATELLITE)
    {
        /* Verify if the device number is valid */
        if(device_no >= gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            return NOT_OK;
        }

        if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
        {
            tuner_status.mode = TUNER_MODE_SAT_DVB_S2;
        }
        else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
        {
            tuner_status.mode = TUNER_MODE_SAT_DVB_S;
        }
#ifdef SHIM_CONFIG_ABS_SUPPORT
        else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_ABS_S)
        {
            tuner_status.mode = TUNER_MODE_ABS_S;
        }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

        /* Get the current tuner status by calling TUNER_GET_STATUS */
        if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tuner_status) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for device %d errno = %d",(int)device_no, errno);
            status = NOT_OK;
        }

        if(status == OK)
        {

        if(isgenie)
        {
            if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
            {
               tuner_status.u.DVBS2.signalStrength=0;
               *signal_strength_p = 0;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 device_no[%d] Signal Strength = %d. Normalized signal strength(0-255) = %d",device_no, tuner_status.u.DVBS2.signalStrength,*signal_strength_p);
            }
            else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
            {
                tuner_status.u.DVBS.signalStrength=0;
                *signal_strength_p = 0;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S device_no[%d] Signal Strength = %d. Normalized signal strength(0-255) = %d",device_no, tuner_status.u.DVBS.signalStrength,*signal_strength_p);
            }
        }
        else
        {
            if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
            {
#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
                if (!(tuner_status.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC))
                {
                    *signal_strength_p = 0;
                }
                else
#endif
                {
                     strength_range= (UBYTE)(gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMax - gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin);
                     strength_offset = (UBYTE)(tuner_status.u.DVBS2.signalStrength - gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin);
                     *signal_strength_p = (UBYTE)((strength_offset * 255) / strength_range);
                     TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S2 device_no[%d] Signal Strength = %d. Normalized signal strength(0-255) = %d",device_no, tuner_status.u.DVBS2.signalStrength,*signal_strength_p);

                 if(tuner_status.u.DVBS2.signalStrength <= gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin)
                 {
                     *signal_strength_p = 0;
                 }
                 if(tuner_status.u.DVBS2.signalStrength >= gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMax)
                 {
                     *signal_strength_p = 255;
                 }
            }
            }
            else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
            {
#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
                if (!(tuner_status.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC))
                {
                    *signal_strength_p = 0;
                }
                else
#endif
                {
                     strength_range= (UBYTE)(gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMax - gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMin);
                     strength_offset = (UBYTE)(tuner_status.u.DVBS.signalStrength - gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMin);
                     *signal_strength_p = (UBYTE)((strength_offset * 255) / strength_range);
                     TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-S device_no[%d] Signal Strength = %d. Normalized signal strength(0-255) = %d",device_no, tuner_status.u.DVBS.signalStrength,*signal_strength_p);

                 if(tuner_status.u.DVBS.signalStrength <= gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMin)
                 {
                      *signal_strength_p = 0;
                 }
                 if(tuner_status.u.DVBS.signalStrength >= gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMax)
                 {
                      *signal_strength_p = 255;
                 }
            }
            }

#ifdef SHIM_CONFIG_ABS_SUPPORT
            if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_ABS_S)
            {
                strength_range= (UBYTE)(gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMax - gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMin);
                strength_offset = (UBYTE)(((TunerStatusABSS *)(tuner_status.u.reserved))->signalStrength - gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMin);
                *signal_strength_p = (UBYTE)((strength_offset * 255) / strength_range);
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABS-S device_no[%d] Signal Strength = %d. Normalized signal strength(0-255) = %d",device_no, ((TunerStatusABSS *)tuner_status.u.reserved)->signalStrength,*signal_strength_p);

                if(((TunerStatusABSS *)(tuner_status.u.reserved))->signalStrength <= gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMin)
                {
                    *signal_strength_p = 0;
                }
                if(((TunerStatusABSS *)(tuner_status.u.reserved))->signalStrength >= gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMax)
                {
                    *signal_strength_p = 255;
                }
            }
#endif /* SHIM_CONFIG_ABS_SUPPORT */
        }

    }
        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
            return NOT_OK;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  : %d",status);
        return status;
    }
#endif /*SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    else if(front_end == CABLE)
    {
        /* Verify if the device number is valid */
        if(device_no >= gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }
        if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_A)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_A;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_B)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_B;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_C)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_C;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_D)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_D;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            return NOT_OK;
        }
        else
        {
            /* Get the current tuner status by calling TUNER_GET_STATUS */
            if(TUNER_IOCTL(gCABLEFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for device %d errno = %d",(int)device_no, errno);
                status =  NOT_OK;
            }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                return NOT_OK;
            }
        }

        if(status == OK){
#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
            if (!(tuner_status.u.cable.signalStatus & TUNER_SIGNAL_SYNC))
                *signal_strength_p = 0;
            else
#endif
                *signal_strength_p = tuner_status.u.cable.signalStrength;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE: device_no[%d] Signal Strength = %d", device_no,*signal_strength_p);

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  : %d",status);
        return status;
    }
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    if(front_end == TERRESTRIAL)
    {
        if(device_no >= gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetRfSignalStrengthXt: Is called with wrong device number");
            return PARAMETER_ERROR;
        }

        if ( !gTERRFE[device_no].bIsPluggable )
        {
        switch(gTERRFE[device_no].configuredMode)
        {
            case TUNER_MODE_TER_DVB_T:
                  tuner_status.mode = TUNER_MODE_TER_DVB_T;
            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
            case TUNER_MODE_TER_DVB_T2:
                {
                  tuner_status.mode = TUNER_MODE_TER_DVB_T2;
                  tuner_status.u.DVBT2.flags = TUNER_STATUS_DVBT2_SSI;
                }
            break;
#endif
            case TUNER_MODE_TER_ATSC:
                  tuner_status.mode = TUNER_MODE_TER_ATSC;
            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
            case TUNER_MODE_TER_ISDB_T:
                  tuner_status.mode = TUNER_MODE_TER_ISDB_T;
            break;
#endif
            default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported Terrestrial Mode");
                return PARAMETER_ERROR;
        }

        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terr-FE OSSemPend failure %d",os_err);
            return NOT_OK;
        }
        else
        {
            if(TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not able to get the Tuner Status ");
                status =  NOT_OK;
            }
            os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Ter-FE OSSemPend failure %d",os_err);
                return NOT_OK;
            }
        }

        if(status == OK)
        {
            switch(tuner_status.mode)
            {
                case TUNER_MODE_TER_DVB_T:
                {
                    *signal_strength_p = tuner_status.u.DVBT.signalStrength;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE: DVB-T device_no[%d] Signal Strength = %d",device_no,*signal_strength_p);
                }
                break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
                {
                    *signal_strength_p = tuner_status.u.DVBT2.signalStrength;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE: DVB-T2 device_no[%d] Signal Strength = %d",device_no,*signal_strength_p);
                }
                break;
#endif
                case TUNER_MODE_TER_ATSC:
                {
                    *signal_strength_p = tuner_status.u.ATSC.signalStrength;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE: ATSC-T device_no[%d] Signal Strength = %d",device_no,*signal_strength_p);
                }
                break;

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
                {
                    *signal_strength_p = tuner_status.u.ISDBT.signalStrength;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE: ISDB-T device_no[%d] Signal Strength = %d",device_no,*signal_strength_p);
                }
                break;
#endif
                default:
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported Terrestrial Mode");
                    return NOT_OK;
                }
            }
        }
         }
#ifdef SHIM_USB_TUNER_SUPPORT
       else
       {
            if(gTERRFE[device_no].modes & XUSB_TUNER_MODE_TER_DVB_T)
            {
                xusbtunerstatus.mode = XUSB_TUNER_MODE_TER_DVB_T;
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetRfSignalStrengthXt: unsupported Terrestrial Mode");
                return PARAMETER_ERROR;
            }

            OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt - Sat OSSemPend failure %d",os_err);
                return NOT_OK;
            }
            else
            {
                if(xusb_tuner_get_status(gTERRFE[device_no].fd, &xusbtunerstatus) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetRfSignalStrengthXt: Not able to get the Tuner Status ");
                    status =  NOT_OK;
                }
                os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt - Sat OSSemPend failure %d",os_err);
                    return NOT_OK;
                }
            }

            if(status == OK)
            {
                if (xusbtunerstatus.mode == XUSB_TUNER_MODE_TER_DVB_T)
                {
                    *signal_strength_p = xusbtunerstatus.u.dvbt.signalStrength;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE: DVB-T device_no[%d] Signal Strength = %d",device_no,*signal_strength_p);
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetRfSignalStrengthXt: unsupported Terrestrial Mode");
                    return NOT_OK;
                }
            }
       }
#endif /* SHIM_USB_TUNER_SUPPORT */

        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Status  : %d",status);
        return status;
    }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
    else /* Unknown front end type. */
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unsupported front_end type =%d passed",front_end);
        return HARDWARE_RESTRICTION;
    }

    return status;
}
/******************************************************************************
 * Function:      HDIGetRfSignalStrengthCapXt()
 * Inputs:        - front_end     = front end type
 *                   - device_no     = device id
 * Outputs:      - strength_caps_p
 * Returns:       HDI_STATUS
 * Description:   To return the actual values for signal strength max and minimum values unlike the normalised values which is sent by HDIGetRfSignalStrengthXt
 ******************************************************************************/
    HDI_STATUS HDIGetRfSignalStrengthCapXt( RF_FRONT_ENDS front_end,
                                                   DEVICE_NO device_no,
                                                   RF_STRENGTH_CAPS *strength_caps_p)
{
        HDI_STATUS status = OK;
    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "Status  : %d",status);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    int dev_no=device_no;
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    if(strength_caps_p==NULL)
    {
        status= PARAMETER_ERROR;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"strength_caps_p is NULL");
        return status;
    }
    switch(front_end)
    {
        case SATELLITE:
#ifdef SAT_FRONTEND_SUPPORTED
        if(device_no >= gTotalSatTuners)
           {
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
               return PARAMETER_ERROR;
           }

        if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
        {
            strength_caps_p->signal_strength_max=gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMax;
            strength_caps_p->signal_strength_min=gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.signalStrengthMin;
        }

        if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
        {
            strength_caps_p->signal_strength_max=gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMax;
            strength_caps_p->signal_strength_min=gSATFE.TunerDevice[device_no].dvbs_tuner_caps.u.DVBS.signalStrengthMin;
        }

#ifdef SHIM_CONFIG_ABS_SUPPORT
        if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_ABS_S)
        {
            strength_caps_p->signal_strength_max = gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMax;
            strength_caps_p->signal_strength_min = gSATFE.TunerDevice[device_no].abss_tuner_caps.signalStrengthMin;
        }
#endif  /*SHIM_CONFIG_ABS_SUPPORT*/
#endif   /*SAT_FRONTEND_SUPPORTED*/
        break;
        case CABLE:
#ifdef CABLE_FRONTEND_SUPPORTED
        if(device_no >= gTotalCableTuners)
          {
              TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
              return PARAMETER_ERROR;
          }

        strength_caps_p->signal_strength_min  = gCABLEFE[device_no].tuner_caps.u.cable.signalStrengthMin;
        strength_caps_p->signal_strength_max = gCABLEFE[device_no].tuner_caps.u.cable.signalStrengthMax;
#endif /*CABLE_FRONTEND_SUPPORTED*/
        break;

        case TERRESTRIAL:
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
            if(device_no >= gTotalTerrestrialTuners)
              {
                  TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
                  return PARAMETER_ERROR;
              }

            switch(gTERRFE[device_no].configuredMode)
            {
                case TUNER_MODE_TER_DVB_T:
                    strength_caps_p->signal_strength_min = gTERRFE[device_no].tuner_caps.u.DVBT.signalStrengthMin;
                    strength_caps_p->signal_strength_max = gTERRFE[device_no].tuner_caps.u.DVBT.signalStrengthMax;
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
                    strength_caps_p->signal_strength_min  = gTERRFE[device_no].capsDVBT2.signalStrengthMin;
                    strength_caps_p->signal_strength_max = gTERRFE[device_no].capsDVBT2.signalStrengthMax;
                    break;
#endif
                case TUNER_MODE_TER_ATSC:
                    strength_caps_p->signal_strength_min  = gTERRFE[device_no].tuner_caps.u.ATSC.signalStrengthMin;
                    strength_caps_p->signal_strength_max = gTERRFE[device_no].tuner_caps.u.ATSC.signalStrengthMax;
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT

                case TUNER_MODE_TER_ISDB_T:
                    strength_caps_p->signal_strength_min  = gTERRFE[device_no].capsISDBT.signalStrengthMin;
                    strength_caps_p->signal_strength_max  = gTERRFE[device_no].capsISDBT.signalStrengthMax;
                    break;
#endif
                default:
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Unknown default Terrestrial case");
                break;
            }
#ifdef SHIM_USB_TUNER_SUPPORT
            if(gTERRFE[device_no].modes&XUSB_TUNER_MODE_TER_DVB_T)
            {
                strength_caps_p->signal_strength_min = gTERRFE[device_no].usbtuner_caps.u.dvbt.signalStrengthMin;
                strength_caps_p->signal_strength_max  = gTERRFE[device_no].usbtuner_caps.u.dvbt.signalStrengthMax;
            }
#endif  /*SHIM_USB_TUNER_SUPPORT*/
#endif  /*TERRESTRIAL_FRONTEND_SUPPORTED*/
            break;

            default:
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Unknown default case");
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"strength_caps_p->signal_strength_min= %d\nstrength_caps_p->signal_strength_max=%d",strength_caps_p->signal_strength_min,strength_caps_p->signal_strength_max);

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Status  : %d",status);
    return status;
}



HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no,
        uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate)
{
    HDI_STATUS retval = OK;
    TunerStatus tuner_status;
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerStatus xusbtunerstatus;
#endif /* SHIM_USB_TUNER_SUPPORT */
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    UBYTE os_err=OS_NO_ERR;
#endif

#ifdef SHIM_CONFIG_ABS_SUPPORT
        TunerStatusABSS tunerstatus_abss;
#endif

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    int dev_no=device_no;
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Frontend  :%d, DeviceNo :%d",front_end,device_no);

    if (FALSE == SHIM_IsDeviceInserted(device_no, front_end))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    memset(&tuner_status,0,sizeof(tuner_status));

#ifdef SHIM_CONFIG_ABS_SUPPORT
    tuner_status.u.reserved = &tunerstatus_abss;
#endif

    /* Validate the input parameters */
    if((error_count_p == NULL) || (count_window_p == NULL))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");
        return PARAMETER_ERROR;
    }

#ifdef SAT_FRONTEND_SUPPORTED
    if(front_end == SATELLITE)
    {
        if(device_no >= gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            if( TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].ConfiguredMode )
            {
                tuner_status.mode = TUNER_MODE_SAT_DVB_S2;
            }
            else if( TUNER_MODE_SAT_DVB_S & gSATFE.TunerDevice[device_no].ConfiguredMode)
            {
                tuner_status.mode = TUNER_MODE_SAT_DVB_S;
            }
#ifdef SHIM_CONFIG_ABS_SUPPORT
            else if( TUNER_MODE_ABS_S & gSATFE.TunerDevice[device_no].ConfiguredMode)
            {
                tuner_status.mode = TUNER_MODE_ABS_S;
            }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

            /* Get the current tuner status by calling TUNER_GET_STATUS */
            if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tuner_status) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for device %d errno = %d",(int)device_no, errno);
                retval = NOT_OK;
            }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                retval= NOT_OK;
            }

        if(retval == OK)
        {
                if(isgenie)
                {
                      if( TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].ConfiguredMode)
                      {
                           *error_count_p = 0;
                           *count_window_p = 0;
                           *locked_fec_rate = FEC_NONE;
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE:DVB-S2 device_no[%d] Error count = %d Error Window = %d",device_no, *error_count_p,*count_window_p);
                      }
                      else if( TUNER_MODE_SAT_DVB_S == gSATFE.TunerDevice[device_no].ConfiguredMode )
                      {
                           *error_count_p = 0;
                           *count_window_p = 0;
                           *locked_fec_rate = FEC_NONE;
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE: DVB-S device_no[%d] Error count = %d Error Window = %d",device_no, *error_count_p,*count_window_p);
                      }
                }
                else
                {
                      if( TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].ConfiguredMode)
                      {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner_status[DVB-S2]:Fre:%x, Sym:%x, fec:%x, inv:%x,berC:0x, berW:%x, sigstat:%x,sigstren:%x RollOff:%x \n",
                        tuner_status.u.DVBS2.frequency,
                        tuner_status.u.DVBS2.symbolRate,
                        tuner_status.u.DVBS2.fec,
                        tuner_status.u.DVBS2.inversion,
                        tuner_status.u.DVBS2.berCount,
                        tuner_status.u.DVBS2.berWindow,
                        tuner_status.u.DVBS2.signalStatus,
                        tuner_status.u.DVBS2.signalStrength,
                        tuner_status.u.DVBS2.rollOff);

#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
                        if (!(tuner_status.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC))
                        {
                        *error_count_p = 0;
                        *count_window_p = 0;
                        *locked_fec_rate = FEC_NONE;
                        }else
#endif
                        {
                           *error_count_p = tuner_status.u.DVBS2.berCount;
                           *count_window_p = tuner_status.u.DVBS2.berWindow;
                           *locked_fec_rate = SHIMCdiToHdiFEC(tuner_status.u.DVBS2.fec);
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE:DVB-S2 device_no[%d] Error count = %d Error Window = %d",device_no, *error_count_p,*count_window_p);
                      }
                      }
                      else if( TUNER_MODE_SAT_DVB_S == gSATFE.TunerDevice[device_no].ConfiguredMode )
                      {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner_status[DVB-S]:Fre:%x, Sym:%x, Fec:%x, Inv:%x, BerC:0x, BerW:%x, SigStat:%x,SigStrength:%x \n",
                        tuner_status.u.DVBS.frequency,
                        tuner_status.u.DVBS.symbolRate,
                        tuner_status.u.DVBS.fec,
                        tuner_status.u.DVBS.inversion,
                        tuner_status.u.DVBS.berCount,
                        tuner_status.u.DVBS.berWindow,
                        tuner_status.u.DVBS.signalStatus,
                        tuner_status.u.DVBS.signalStrength);

#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
                        if (!(tuner_status.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC))
                        {
                        *error_count_p = 0;
                        *count_window_p = 0;
                        *locked_fec_rate = FEC_NONE;
                        }else
#endif
                        {
                           *error_count_p = tuner_status.u.DVBS.berCount;
                           *count_window_p = tuner_status.u.DVBS.berWindow;
                           *locked_fec_rate = SHIMCdiToHdiFEC(tuner_status.u.DVBS.fec);
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE: DVB-S device_no[%d] Error count = %d Error Window = %d",device_no, *error_count_p,*count_window_p);
                      }
                      }

#ifdef SHIM_CONFIG_ABS_SUPPORT
                      else if( TUNER_MODE_ABS_S == gSATFE.TunerDevice[device_no].ConfiguredMode )
                      {
                            *error_count_p = ((TunerStatusABSS *)tuner_status.u.reserved)->berCount;
                            *count_window_p = ((TunerStatusABSS *)tuner_status.u.reserved)->berWindow;
                            *locked_fec_rate = FEC_NONE;
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE: ABS-S device_no[%d] Error count = %d Error Window = %d",device_no, *error_count_p,*count_window_p);
                      }
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                }
            }
        }
    }
#endif /*SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    if(front_end == CABLE)
    {
        if(device_no >= gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }
        if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_A)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_A;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_B)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_B;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_C)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_C;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_D)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_D;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
         TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend : CABLE, Mode:%d",gCABLEFE[device_no].mode);

            /* Get the current tuner status by calling TUNER_GET_STATUS */
            if(TUNER_IOCTL(gCABLEFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for device %d errno = %d",(int)device_no, errno);
                retval =  NOT_OK;
            }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
                retval= NOT_OK;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE: device_no[%d] Error count = %d Error Window = %d",
                device_no, tuner_status.u.cable.berCount,tuner_status.u.cable.berWindow);
        }

        if(retval == OK)
        {
#ifdef ZERO_SIGNAL_STRENGTH_ON_NOLOCK
            if (!(tuner_status.u.cable.signalStatus & TUNER_SIGNAL_SYNC))
            {
                *error_count_p = 0;
                *count_window_p = 0;
                *locked_fec_rate = FEC_NONE;
            }else
#endif
            {
                *error_count_p = tuner_status.u.cable.berCount;
                *count_window_p = tuner_status.u.cable.berWindow;
                *locked_fec_rate = FEC_NONE;
            }
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE: Error count = %d Error Window = %d",*error_count_p,*count_window_p);
    }
#endif
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        if(front_end == TERRESTRIAL)
        {
            if(device_no >= gTotalTerrestrialTuners)
            {
                return PARAMETER_ERROR;
            }

            if ( !gTERRFE[device_no].bIsPluggable )
            {
            switch(gTERRFE[device_no].configuredMode)
            {
                case TUNER_MODE_TER_DVB_T:
                  tuner_status.mode = TUNER_MODE_TER_DVB_T;
                  break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
                {
                  tuner_status.mode = TUNER_MODE_TER_DVB_T2;
                  tuner_status.u.DVBT2.flags = TUNER_STATUS_DVBT2_BER;
                }
                  break;
#endif
                case TUNER_MODE_TER_ATSC:
                  tuner_status.mode = TUNER_MODE_TER_ATSC;
                  break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
                  tuner_status.mode = TUNER_MODE_TER_ISDB_T;
                  break;
#endif
                default:
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuner mode not Supported");
                    return PARAMETER_ERROR;
            }

            OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TER OSSemPend failure %d",os_err);
                retval =  NOT_OK;
            }
            else
            {
                if(TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not able to get the Tuner Status ");
                    retval =  NOT_OK;
                }
                os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TER OSSemPend failure %d",os_err);
                    retval= NOT_OK;
                }
            }

            if(retval == OK)
            {
                switch (tuner_status.mode)
                {
                    case TUNER_MODE_TER_DVB_T:
                    {
                        *error_count_p = tuner_status.u.DVBT.berCount;
                        *count_window_p = tuner_status.u.DVBT.berWindow;
                        *locked_fec_rate = FEC_NONE;
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T-FE: device_no[%d] Error count = %d Error Window = %d",
                            device_no, tuner_status.u.DVBT.berCount,tuner_status.u.DVBT.berWindow);
                    }
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                    case TUNER_MODE_TER_DVB_T2:
                    {
                        *error_count_p = tuner_status.u.DVBT2.berCount;
                        *count_window_p = tuner_status.u.DVBT2.berWindow;
                        *locked_fec_rate = FEC_NONE;
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T2-FE: device_no[%d] Error count = %d Error Window = %d",
                                        device_no, tuner_status.u.DVBT2.berCount,tuner_status.u.DVBT2.berWindow);
                    }
                    break;
#endif
                    case TUNER_MODE_TER_ATSC:
                    {
                        *error_count_p = tuner_status.u.ATSC.berCount;
                        *count_window_p = tuner_status.u.ATSC.berWindow;
                        *locked_fec_rate = SHIMCdiToHdiFEC(tuner_status.u.ATSC.fec);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ATSC_T-FE: device_no[%d] Error count = %d Error Window = %d",
                            device_no, tuner_status.u.ATSC.berCount,tuner_status.u.ATSC.berWindow);
                    }
                    break;

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                    case TUNER_MODE_TER_ISDB_T:
                    {
                        *error_count_p = tuner_status.u.ISDBT.berCountA;
                        *count_window_p = tuner_status.u.ISDBT.berWindowA;
                        *locked_fec_rate = FEC_NONE;
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                            "ISDB-T-FE: device_no[%d] Error count(A) = %d Error Window(A) = %d signalStrength = %d spectrumInversion = %d signalStatus = %d",
                            device_no, tuner_status.u.ISDBT.berCountA,tuner_status.u.ISDBT.berWindowA,
                            tuner_status.u.ISDBT.signalStrength, tuner_status.u.ISDBT.spectrumInversion, tuner_status.u.ISDBT.signalStatus);
                    }
                    break;
#endif
                    default:
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported Terrestrial Mode");
                        return NOT_OK;
                    }
                }
            }
            }
#ifdef SHIM_USB_TUNER_SUPPORT
             else
             {
                if(gTERRFE[device_no].modes & XUSB_TUNER_MODE_TER_DVB_T)
                {
                    xusbtunerstatus.mode = XUSB_TUNER_MODE_TER_DVB_T;
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt - Tuner mode not Supported %d",os_err);
                    return PARAMETER_ERROR;
                }

                OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                if( OS_NO_ERR != os_err )
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt - Sat OSSemPend failure %d",os_err);
                    retval =  NOT_OK;
                }
                else
                {
                    if(xusb_tuner_get_status(gTERRFE[device_no].fd, &xusbtunerstatus) == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt -Not able to get the Tuner Status ");
                        retval =  NOT_OK;
                    }
                    os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt - Sat OSSemPend failure %d",os_err);
                        retval= NOT_OK;
                    }
                }
                if(retval == OK)
                {
                    if (xusbtunerstatus.mode == XUSB_TUNER_MODE_TER_DVB_T)
                    {
                        *error_count_p = xusbtunerstatus.u.dvbt.berCount;
                        *count_window_p = xusbtunerstatus.u.dvbt.berWindow;
                        *locked_fec_rate = FEC_NONE;
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T-FE: device_no[%d] Error count = %d Error Window = %d",
                            device_no, xusbtunerstatus.u.dvbt.berCount,xusbtunerstatus.u.dvbt.berWindow);
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIGetSignalBERXt: unsupported Terrestrial Mode");
                        return NOT_OK;
                    }
                }
             }
#endif /* SHIM_USB_TUNER_SUPPORT */
        }
#endif

    if (front_end != SATELLITE
        && front_end != CABLE
        && front_end != TERRESTRIAL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unsupported front_end type =%d",front_end);
        return HARDWARE_RESTRICTION;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",retval);
    return retval;
}



/******************************************************************************
 * Function:      HDIGetSignalBERXt()
 * Inputs:        - front_end     = front end type
 *                - device_no     = device id
 * Outputs:       *error_count_p  = The number of input errors in the last
 *                                  completed FEC error count window
 *                *count_window_p = The number of bits in the FEC error count
 *                                  window
 * Returns:       HDI_STATUS
 * Description:
 ******************************************************************************/
 HDI_STATUS HDIGetSignalBERXt (RF_FRONT_ENDS front_end,
                                   DEVICE_NO device_no,
                                   ULONG *error_count_p,
                                   ULONG *count_window_p)
{
    HDI_STATUS status = OK;
    FEC_RATES locked_fec_rate = FEC_NONE;

    status = SHIM_HDIGetSignalBERXt(front_end, device_no,
            error_count_p, count_window_p, &locked_fec_rate);


    return status;

}

/******************************************************************************
 * Function:      HDIGetRfCNRXt()
 * Inputs:        frontend_type    :    front end type
 *                   device no : front end device number
 *                   cnr_p - pointer to CNR storage
 * Ouputs:        None
 * Returns:       Number of frontend devices
 * Description:  - to get the current carrier to noise ratio normalized to be in the range of 0~100.
 ******************************************************************************/
HDI_STATUS HDIGetRfCNRXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *cnr_p)
{
    HDI_STATUS retval = OK;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    USHORT tmpCnr = 0;

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        int dev_no=device_no;
        device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device_no);

    if (FALSE == SHIM_IsDeviceInserted(device_no, front_end))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    if (cnr_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");
         return PARAMETER_ERROR;
    }



     *cnr_p =0;
    retval = SHIM_GetRfCNR(front_end, device_no, &tmpCnr);

    if (retval == OK)
    {
#ifdef SAT_FRONTEND_SUPPORTED
        if (front_end == SATELLITE
            && tmpCnr != 0)
        {
            *cnr_p = (UBYTE) (((tmpCnr- gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin) * 255) / \
                (gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMax-gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin));
        }
#endif /*SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
        if(front_end == CABLE
            && tmpCnr != 0)
        {
            *cnr_p = (UBYTE) (((tmpCnr- gCABLEFE[device_no].tunerCnrCaps.cnrMin) * 255) / \
                (gCABLEFE[device_no].tunerCnrCaps.cnrMax-gCABLEFE[device_no].tunerCnrCaps.cnrMin));
        }
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        if(front_end == TERRESTRIAL
            && tmpCnr != 0)
        {
            if ( !gTERRFE[device_no].bIsPluggable )
            {
            *cnr_p = (UBYTE) (((tmpCnr- gTERRFE[device_no].tunerCnrCaps.cnrMin) * 255) / \
                    (gTERRFE[device_no].tunerCnrCaps.cnrMax-gTERRFE[device_no].tunerCnrCaps.cnrMin));
        }
#ifdef SHIM_USB_TUNER_SUPPORT
            else
            {
                *cnr_p = (UBYTE) (((tmpCnr- gTERRFE[device_no].usbtunerCnrCaps.cnrMin) * 255) / \
                        (gTERRFE[device_no].usbtunerCnrCaps.cnrMax-gTERRFE[device_no].usbtunerCnrCaps.cnrMin));
            }
#endif /* SHIM_USB_TUNER_SUPPORT */
        }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," Normalized CNR [%d] Status:%d", *cnr_p, retval);
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_GetRfCNR failed retval:%d", retval);
    }

#else
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," fe-Type[%d] device-no[%d]", front_end, device_no);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");
     *cnr_p =0;
    retval = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    return retval;
}

/******************************************************************************
 * Function:      H2CFE_NumFrontEnds()
 * Inputs:        frontend_type    :    front end type
 * Ouputs:        None
 * Returns:       Number of frontend devices
 * Description:   This function returns the number of front-end devices identified
 *                by the frontend_type
 ******************************************************************************/
int H2CFE_NumFrontEnds(RF_FRONT_ENDS frontend_type)
{
    switch(frontend_type)
    {
        case SATELLITE:
            return gTotalSatTuners;
        case TERRESTRIAL:
            return gTotalTerrestrialTuners;
        case CABLE:
            return gTotalCableTuners;
        default:
                     TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend type %d not supported",frontend_type);
            return -1;
    }
}


#ifdef SHIM_CONFIG_GENERIC_SIGNAL_SYMMETRY_CNR

/******************************************************************************
 * Function:      HDIGetRfCNRConfXt()
 *
 * Description:   This function used to provide the capabilities of CNR for the given tuner device.
 *
 * Caller:          CORE
 *
 * Parameters:  frontend - [IN] type of front end device among the one of satellite, cable and terrestrial devices
 *                   device_no - [IN] device number
 *                   cnrConfig - [OUT] capabilities of CNR for the given tuner device
 *
 * Returns:       On Success - It returns OK
 *                   On Failure - It returns any of the following
 *                    PARAMETER_ERROR,  FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
HDI_STATUS HDIGetRfCNRConfXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, struct HDI_CNRConf *cnrConfig)
{
    HDI_STATUS retval = OK;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)

    UBYTE os_err=OS_NO_ERR;

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        int dev_no=device_no;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device_no);

    if (cnrConfig == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");

         return PARAMETER_ERROR;
    }

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

            device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/


    switch (front_end)
    {
#ifdef SAT_FRONTEND_SUPPORTED
        case SATELLITE:
        {
        if(device_no >= gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMax,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrDelay,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrScaleFactor);

            cnrConfig->CNRmin = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin;
            cnrConfig->CNRmax = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMax;
            cnrConfig->CNRdelay = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrDelay;
            cnrConfig->CNRScaleFactor = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
        case CABLE:
        {
        if(device_no >= gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cable-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gCABLEFE[device_no].tunerCnrCaps.cnrMin,
            gCABLEFE[device_no].tunerCnrCaps.cnrMax,
            gCABLEFE[device_no].tunerCnrCaps.cnrDelay,
            gCABLEFE[device_no].tunerCnrCaps.cnrScaleFactor);

            cnrConfig->CNRmin = gCABLEFE[device_no].tunerCnrCaps.cnrMin;
            cnrConfig->CNRmax = gCABLEFE[device_no].tunerCnrCaps.cnrMax;
            cnrConfig->CNRdelay = gCABLEFE[device_no].tunerCnrCaps.cnrDelay;
            cnrConfig->CNRScaleFactor = gCABLEFE[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        case TERRESTRIAL:
        {
        if(device_no >= gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terrestrial-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gTERRFE[device_no].tunerCnrCaps.cnrMin,
            gTERRFE[device_no].tunerCnrCaps.cnrMax,
            gTERRFE[device_no].tunerCnrCaps.cnrDelay,
            gTERRFE[device_no].tunerCnrCaps.cnrScaleFactor);

            cnrConfig->CNRmin = gTERRFE[device_no].tunerCnrCaps.cnrMin;
            cnrConfig->CNRmax = gTERRFE[device_no].tunerCnrCaps.cnrMax;
            cnrConfig->CNRdelay = gTERRFE[device_no].tunerCnrCaps.cnrDelay;
            cnrConfig->CNRScaleFactor = gTERRFE[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid FE type : %d for the device[%d]", front_end, device_no);
            retval = PARAMETER_ERROR;
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status  : %s",(retval==OK):"OK"?"NOT_OK");
#else
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," fe-Type[%d] device-no[%d]", front_end, device_no);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");
    retval = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    return retval;
}

/******************************************************************************
 * Function:      HDIGetRfCNRXtED()
 *
 * Description:   This function used to provide the CNR from CDI for the given tuner device.
 *                    The CNR value will be normalised in CORE.
 *
 * Caller:          CORE
 *
 * Parameters:  frontend - [IN] type of front end device among the one of satellite, cable and terrestrial devices
 *                   device_no - [IN] device number
 *                   CNR - [OUT] CNR value for the given tuner device
 *
 * Returns:       On Success - It returns OK
 *                   On Failure - It returns any of the following
 *                    PARAMETER_ERROR,  FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
HDI_STATUS HDIGetRfCNRXtED(RF_FRONT_ENDS front_end, DEVICE_NO device_no, USHORT *CNR )
{
    HDI_STATUS retval = OK;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    USHORT tmpCnr;
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    int dev_no=device_no;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device_no);

    if (CNR == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");

         return PARAMETER_ERROR;
    }

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    *CNR = 0;
    retval = SHIM_GetRfCNR(front_end, device_no, &tmpCnr);

    if (retval == OK)
    {
        *CNR = tmpCnr;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," CNR [%d]", *CNR);

#else
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," fe-Type[%d] device-no[%d]", front_end, device_no);

    if (CNR != NULL)
    {
    *CNR = 0;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");

    retval = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    return retval;
}
#endif /* SHIM_CONFIG_GENERIC_SIGNAL_SYMMETRY_CNR */

/******************************************************************************
 * Function:      HDIGetRfCNRCapabilityXt()
 *
 * Description:   This function used to provide the capabilities of CNR for the given tuner device.
 *
 * Caller:          CORE
 *
 * Parameters:  frontend - [IN] type of front end device among the one of satellite, cable and terrestrial devices
 *                   device_no - [IN] device number
 *                   cnr_caps_p - [OUT] capabilities of CNR for the given tuner device
 *
 * Returns:       On Success - It returns OK
 *                   On Failure - It returns any of the following
 *                    PARAMETER_ERROR,  FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
HDI_STATUS HDIGetRfCNRCapabilityXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_CNR_CAPS *cnr_caps_p)
{
    HDI_STATUS retval = OK;

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    int dev_no=device_no;
#endif  /* SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    UBYTE os_err=OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device_no);


    if (cnr_caps_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");

         return PARAMETER_ERROR;
    }

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    switch (front_end)
    {
#ifdef SAT_FRONTEND_SUPPORTED
        case SATELLITE:
        {
        if(device_no >= gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sat-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMax,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrDelay,
            gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrScaleFactor);

            cnr_caps_p->cnr_min             = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMin;
            cnr_caps_p->cnr_max             = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrMax;
            cnr_caps_p->cnr_delay           = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrDelay;
            cnr_caps_p->cnr_scale_factor    = gSATFE.TunerDevice[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
        case CABLE:
        {
        if(device_no >= gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"cable-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gCABLEFE[device_no].tunerCnrCaps.cnrMin,
            gCABLEFE[device_no].tunerCnrCaps.cnrMax,
            gCABLEFE[device_no].tunerCnrCaps.cnrDelay,
            gCABLEFE[device_no].tunerCnrCaps.cnrScaleFactor);

            cnr_caps_p->cnr_min             = gCABLEFE[device_no].tunerCnrCaps.cnrMin;
            cnr_caps_p->cnr_max             = gCABLEFE[device_no].tunerCnrCaps.cnrMax;
            cnr_caps_p->cnr_delay           = gCABLEFE[device_no].tunerCnrCaps.cnrDelay;
            cnr_caps_p->cnr_scale_factor    = gCABLEFE[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        case TERRESTRIAL:
        {
        if(device_no >= gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terrestrial-FE CNR Caps: CNR Min[%d] Max[%d] Delay[%d] ScaleFactor[%d]",
            gTERRFE[device_no].tunerCnrCaps.cnrMin,
            gTERRFE[device_no].tunerCnrCaps.cnrMax,
            gTERRFE[device_no].tunerCnrCaps.cnrDelay,
            gTERRFE[device_no].tunerCnrCaps.cnrScaleFactor);

             cnr_caps_p->cnr_min                = gTERRFE[device_no].tunerCnrCaps.cnrMin;
             cnr_caps_p->cnr_max                = gTERRFE[device_no].tunerCnrCaps.cnrMax;
             cnr_caps_p->cnr_delay              = gTERRFE[device_no].tunerCnrCaps.cnrDelay;
             cnr_caps_p->cnr_scale_factor       = gTERRFE[device_no].tunerCnrCaps.cnrScaleFactor;
        }
            break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid FE type : %d for the device[%d]", front_end, device_no);
            retval = PARAMETER_ERROR;
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status  : %s",(retval==OK)?"OK":"NOT_OK");
#else
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," fe-Type[%d] device-no[%d]", front_end, device_no);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");
    retval = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    return retval;
}

/******************************************************************************
 * Function:      HDIGetRfCNRXtEx()
 *
 * Description:   This function used to provide the CNR from CDI for the given tuner device.
 *                    The CNR value will be normalised in CORE.
 *
 * Caller:          CORE
 *
 * Parameters:  frontend - [IN] type of front end device among the one of satellite, cable and terrestrial devices
 *                   device_no - [IN] device number
 *                   cnr_p - [OUT] CNR value for the given tuner device
 *
 * Returns:       On Success - It returns OK
 *                   On Failure - It returns any of the following
 *                    PARAMETER_ERROR,  FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
HDI_STATUS HDIGetRfCNRXtEx( RF_FRONT_ENDS front_end, DEVICE_NO device, USHORT* cnr_p)
{
    HDI_STATUS retval = OK;



#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    USHORT tmpCnr;
    #ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        int dev_no=device;
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device);



    if (cnr_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");

         return PARAMETER_ERROR;
    }
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        device=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    *cnr_p = 0;
    retval = SHIM_GetRfCNR(front_end, device, &tmpCnr);

    if (retval == OK)
    {
        *cnr_p = tmpCnr;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," cnr_p[%d]", *cnr_p);

#else
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," fe-Type[%d] device-no[%d]", front_end, device);

    if (cnr_p != NULL)
    {
    *cnr_p = 0;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");

    retval = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

    return retval;
}

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
HDI_STATUS SHIM_GetRfCNR(RF_FRONT_ENDS front_end, DEVICE_NO device_no, USHORT *CNR )
{
    HDI_STATUS retval = OK;
    TunerStatus tuner_status;

#ifdef SHIM_CONFIG_ABS_SUPPORT
    TunerStatusABSS tuner_status_abss;
#endif /* SHIM_CONFIG_ABS_SUPPORT */

#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerStatus xusbtunerstatus;
#endif /* SHIM_USB_TUNER_SUPPORT */
    UBYTE os_err=OS_NO_ERR;
    USHORT tmpCnr;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"fe-Type[%d] device-no[%d]", front_end, device_no);

    if (CNR == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");

         return PARAMETER_ERROR;
    }

    memset(&tuner_status,0,sizeof(tuner_status));

#ifdef SHIM_CONFIG_ABS_SUPPORT
        tuner_status.u.reserved = &tuner_status_abss;
#endif /* SHIM_CONFIG_ABS_SUPPORT */


    switch (front_end)
    {
#ifdef SAT_FRONTEND_SUPPORTED
        case SATELLITE:
        {
        if(device_no >= gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

        if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
        {
            tuner_status.mode = TUNER_MODE_SAT_DVB_S2;
        }
        else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
        {
            tuner_status.mode = TUNER_MODE_SAT_DVB_S;
        }

#ifdef SHIM_CONFIG_ABS_SUPPORT
        else if(gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_ABS_S)
        {
            tuner_status.mode = TUNER_MODE_ABS_S;
        }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unsupported Satellite mode! ");
            return PARAMETER_ERROR;
            }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval = NOT_OK;
        }
             else
             {
        /* Get the current tuner status by calling TUNER_GET_STATUS */
        if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tuner_status) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for sat-FE device %d errno = %d:%s",(int)device_no, errno, strerror(errno));
            retval = NOT_OK;
        }

        if(retval == OK)
        {
                if(((gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S2)
                                        && (tuner_status.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC))
                            || ((gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_SAT_DVB_S)
                                        && (tuner_status.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC))
#ifdef SHIM_CONFIG_ABS_SUPPORT
                            || ((gSATFE.TunerDevice[device_no].ConfiguredMode & TUNER_MODE_ABS_S)
                                        && (tuner_status.u.reserved->signalStatus & TUNER_SIGNAL_SYNC))
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                                                                                                        ) /* SYNC Locked or scan locked */
                    {
                            /* Get the current tuner cnr value by calling TUNER_GET_CNR */
                            if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_CNR, &tmpCnr) == -1)
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR returned failure for sat-FE device %d errno = %d:%s",(int)device_no, errno,strerror(errno));
                                retval = NOT_OK;
                            }

                            if(retval == OK)
                            {
                                *CNR = tmpCnr;
                            }
                    }
                    else /* carrier locked, demod locked, scan tuning OR scan failed */
                    {
                           *CNR = 0;
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Signal not locked! Unable to get the CNT for the sat-FE device[%d] CNR[%d]",device_no, *CNR);
                    }
        }

        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                    retval = NOT_OK;
        }
        }

        }
            break;
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
        case CABLE:
        {
        if(device_no >= gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return PARAMETER_ERROR;
        }

        if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_A)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_A;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_B)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_B;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_C)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_C;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_D)
        {
            tuner_status.mode = TUNER_MODE_CAB_ANNEX_D;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval = NOT_OK;
        }
        else
        {
            /* Get the current tuner status by calling TUNER_GET_STATUS */
            if(TUNER_IOCTL(gCABLEFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for Cable-FE device %d errno = %d:%s",(int)device_no, errno, strerror(errno));
                retval =  NOT_OK;
            }

                    if (tuner_status.u.cable.signalStatus & TUNER_SIGNAL_SYNC)
                    {
                        /* Get the current tuner cnr value by calling TUNER_GET_CNR */
                        if(TUNER_IOCTL(gCABLEFE[device_no].fd, TUNER_GET_CNR, &tmpCnr) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR returned failure for Cable-FE device %d errno = %d:%s",(int)device_no, errno,strerror(errno));
                            retval = NOT_OK;
                        }

                        if(retval == OK)
                        {
                            *CNR = tmpCnr;
                        }
                    }
                    else /* carrier locked, demod locked, scan tuning OR scan failed */
                    {
                           *CNR = 0;
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Signal not locked! Unable to get the CNT for the cable-FE device[%d] CNR[%d]",device_no, *CNR);
                    }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Cable-FE OSSemPost returned failure %d",os_err);
                        retval = NOT_OK;
            }
        }
        }
            break;
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        case TERRESTRIAL:
        {
           if(device_no >= gTotalTerrestrialTuners)
           {
              TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
              return PARAMETER_ERROR;
           }

            if ( !gTERRFE[device_no].bIsPluggable )
            {
               switch(gTERRFE[device_no].configuredMode)
               {
                  case TUNER_MODE_TER_DVB_T:
                    tuner_status.mode = TUNER_MODE_TER_DVB_T;
                  break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                  case TUNER_MODE_TER_DVB_T2:
                  {
                    tuner_status.mode = TUNER_MODE_TER_DVB_T2;
                    /*tuner_status.u.DVBT2.flags = TUNER_STATUS_DVBT2_SSI;*/
                  }
                  break;
#endif
                case TUNER_MODE_TER_ATSC:
                  tuner_status.mode = TUNER_MODE_TER_ATSC;
            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
                  tuner_status.mode = TUNER_MODE_TER_ISDB_T;
            break;
#endif
                default:
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuner mode not Supported ");
                return PARAMETER_ERROR;
            }

        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
         retval = NOT_OK;
        }
        else
        {
        if(TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_STATUS,&tuner_status) == -1)
        {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for Terrestrial-FE  device %d errno = %d:%s",(int)device_no, errno, strerror(errno));
                retval =  NOT_OK;
        }

            if (((gTERRFE[device_no].modes & TUNER_MODE_TER_DVB_T)
                            && tuner_status.u.DVBT.signalStatus & TUNER_SIGNAL_SYNC)
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                || ((gTERRFE[device_no].modes & TUNER_MODE_TER_DVB_T2)
                            && tuner_status.u.DVBT2.signalStatus & TUNER_SIGNAL_SYNC)
#endif
                || ((gTERRFE[device_no].modes & TUNER_MODE_TER_ATSC)
                            && tuner_status.u.ATSC.signalStatus & TUNER_SIGNAL_SYNC)
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                || ((gTERRFE[device_no].modes & TUNER_MODE_TER_ISDB_T)
                            && tuner_status.u.ISDBT.signalStatus & TUNER_SIGNAL_SYNC)
#endif
                )
            {
                /* Get the current tuner cnr value by calling TUNER_GET_CNR */
                if(TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_CNR, &tmpCnr) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR returned failure for Terrestrial-FE device %d errno = %d:%s",(int)device_no, errno,strerror(errno));
                    retval = NOT_OK;
                }

                if(retval == OK)
                {
                    *CNR = tmpCnr;
                }
            }
            else /* carrier locked, demod locked, scan tuning OR scan failed */
            {
                   *CNR = 0;
                   TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Signal not locked! Unable to get the CNT for the Terrestrial-FE device[%d] CNR[%d]",device_no, *CNR);
            }

        os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
                    retval = NOT_OK;
        }
        }
        }
#ifdef SHIM_USB_TUNER_SUPPORT
             else
             {
                if(gTERRFE[device_no].modes & XUSB_TUNER_MODE_TER_DVB_T)
                {
                xusbtunerstatus.mode = XUSB_TUNER_MODE_TER_DVB_T;
            }
                else
                {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported Terrestrial Mode");
                return PARAMETER_ERROR;
                }

                OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                if( OS_NO_ERR != os_err )
                {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
                 retval = NOT_OK;
                }
                else
                {
                if(xusb_tuner_get_status(gTERRFE[device_no].fd, &xusbtunerstatus) == -1)
                {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS returned failure for Terrestrial-FE  device %d errno = %d:%s",(int)device_no, errno, strerror(errno));
                        retval =  NOT_OK;
                }

                    if (((gTERRFE[device_no].modes & XUSB_TUNER_MODE_TER_DVB_T)
                                    && xusbtunerstatus.u.dvbt.signalStatus & XUSB_TUNER_SIGNAL_SYNC))
                    {
                        /* Get the current tuner cnr value by calling TUNER_GET_CNR */
                        if(xusb_tuner_get_cnr(gTERRFE[device_no].fd,&tmpCnr) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_CNR returned failure for Terrestrial-FE device %d errno = %d:%s",(int)device_no, errno,strerror(errno));
                            retval = NOT_OK;
                        }

                        if(retval == OK)
                        {
                            *CNR = tmpCnr;
                        }
                    }
                    else /* carrier locked, demod locked, scan tuning OR scan failed */
                    {
                           *CNR = 0;
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Signal not locked! Unable to get the CNT for the Terrestrial-FE device[%d] CNR[%d]",device_no, *CNR);
                    }

                os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE OSSemPend failure %d",os_err);
                            retval = NOT_OK;
                }
                }
             }
#endif /* SHIM_USB_TUNER_SUPPORT */
        }
            break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid FE type : %d for the device[%d]", front_end, device_no);
            retval = PARAMETER_ERROR;
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"CNR[%d] status: %d", *CNR, retval);

    return retval;
}
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */

BOOLEAN SHIM_MapTunerInfo ( int frontEndFD, uint32_t modes,int device_no,
                                                        int  typemapslot,char *devname,BOOLEAN bIsUSBType )
{
    uint32_t tmpModes = 0, bitPos = 0;
    bool isValidTunerPresent;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"frontEndFD:%d modes:%u device_no:%d typemapslot:%d devname:%s bIsUSBType:%d",
        frontEndFD,modes,device_no,typemapslot,devname,bIsUSBType);

        tmpModes = modes;
        bitPos=1;
        isValidTunerPresent = FALSE;
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        while (tmpModes)
        {
            switch(tmpModes & (bitPos))
            {
#ifdef SAT_FRONTEND_SUPPORTED
                case TUNER_MODE_SAT_DVB_S:
                case TUNER_MODE_SAT_DVB_S2:
#ifdef SHIM_CONFIG_ABS_SUPPORT
                case TUNER_MODE_ABS_S:
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                    if ((typeMap[typemapslot].device_num != device_no)
                        || ((typeMap[typemapslot].type & SHIM_SATELLITE_FE) != SHIM_SATELLITE_FE))
                    {
                        UBYTE tunerslot = gTotalSatTuners;

                        typeMap[typemapslot].fd = frontEndFD;
                        typeMap[typemapslot].type |= SHIM_SATELLITE_FE;
                        typeMap[typemapslot].active_frontend_type = SHIM_SATELLITE_FE;
                        typeMap[typemapslot].indexWithinFEType |= (gTotalSatTuners & SHIM_BYTE_MASK_FE_INDEX);
                        typeMap[typemapslot].device_num = device_no;
                        typeMap[typemapslot].IsInserted = TRUE;


                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                            "SATELLITE tuner: modes[0x%x] device_no[%d] fd[%d] indexWithinFEType[%d]",
                            modes, device_no, typeMap[typemapslot].fd,typeMap[typemapslot].indexWithinFEType);

                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeSatFESlot(devname);
                            typeMap[typemapslot].bIsPluggable = bIsUSBType;
                        }

                        SHIMInitializeSatFe(device_no,frontEndFD,modes,tunerslot,devname,bIsUSBType);

                       gTotalSatTuners++;
                       isValidTunerPresent = TRUE;
                    }
                    break;
#endif /* SAT_FRONTEND_SUPPORTED */
#ifdef CABLE_FRONTEND_SUPPORTED
                case TUNER_MODE_CAB_ANNEX_A:
                case TUNER_MODE_CAB_ANNEX_B:
                case TUNER_MODE_CAB_ANNEX_C:
                case TUNER_MODE_CAB_ANNEX_D:
                    if ((typeMap[typemapslot].device_num != device_no)
                        || ((typeMap[typemapslot].type & SHIM_CABLE_FE) != SHIM_CABLE_FE))
                    {
                        UBYTE tunerslot = gTotalCableTuners;

                        typeMap[typemapslot].fd = frontEndFD;
                        typeMap[typemapslot].type |= SHIM_CABLE_FE;
                        typeMap[typemapslot].active_frontend_type = SHIM_CABLE_FE;
                        typeMap[typemapslot].indexWithinFEType |= ((gTotalCableTuners & SHIM_BYTE_MASK_FE_INDEX) << SHIM_CABLE_FE_INDEX_POSITION);
                        typeMap[typemapslot].device_num = device_no;
                        typeMap[typemapslot].IsInserted = TRUE;

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                                "CABLE tuner: modes[0x%x] device_no[%d] fd[%d] indexWithinFEType[%lu]",
                                modes, device_no, typeMap[typemapslot].fd,
                                ((typeMap[typemapslot].indexWithinFEType >> SHIM_CABLE_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX));

                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeCableFESlot(devname);
                             typeMap[typemapslot].bIsPluggable = bIsUSBType;
                        }

                        SHIMInitializeCableFe(device_no,frontEndFD,modes,tunerslot,devname,bIsUSBType);

                       gTotalCableTuners++;
                       isValidTunerPresent = TRUE;
                    }

                    break;
#endif /* CABLE_FRONTEND_SUPPORTED */
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
#endif
                case TUNER_MODE_TER_DVB_T:
                case TUNER_MODE_TER_ATSC:
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
#endif
                    if ((typeMap[typemapslot].device_num != device_no)
                        || ((typeMap[typemapslot].type & SHIM_TERRESTRIAL_FE) != SHIM_TERRESTRIAL_FE))
                    {
                        UBYTE tunerslot = gTotalTerrestrialTuners;

                        typeMap[typemapslot].fd = frontEndFD;
                        typeMap[typemapslot].type |= SHIM_TERRESTRIAL_FE;
                        typeMap[typemapslot].active_frontend_type = SHIM_TERRESTRIAL_FE;
                        typeMap[typemapslot].indexWithinFEType |= ((gTotalTerrestrialTuners & SHIM_BYTE_MASK_FE_INDEX) << SHIM_TERRESTRIAL_FE_INDEX_POSITION);
                        typeMap[typemapslot].device_num = device_no;
                        typeMap[typemapslot].IsInserted = TRUE;

                        /*Only copy the devicename for the first time*/
                        if ( typeMap[typemapslot].devicename[0] == '\0')
                        {
                            strcpy(typeMap[typemapslot].devicename,devname);

                        }

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                                "TERRESTRIAL tuner: modes[0x%x] device_no[%d] fd[%d] indexWithinFEType[%lu] devname:%s",
                                modes, device_no, typeMap[typemapslot].fd,
                                ((typeMap[typemapslot].indexWithinFEType >> SHIM_TERRESTRIAL_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX),
                                typeMap[typemapslot].devicename);

                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeTerrFESlot(devname);
                             typeMap[typemapslot].bIsPluggable = bIsUSBType;
                        }

                        SHIMInitializeTerrestrialFe(device_no, frontEndFD, modes,tunerslot,devname,bIsUSBType);

                        gTotalTerrestrialTuners++;
                        isValidTunerPresent = TRUE;
                    }

                break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                case INVALID_TUNER_MODE:
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Tuner mode not matching, Do next check: tmpModes[0x%x] modes[0x%x] device_no[%d] ",tmpModes, modes, device_no );

                    break;
                default:
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"tuner type not matched, searching for next tuner type!: modes[%#x] device_no[%d] ",
                                modes, device_no );

                    break;
            }

            tmpModes = tmpModes & (~(bitPos));
            bitPos =  bitPos << 1;
        }

        if ((SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE == typeMap[typemapslot].type )
            || (SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_TERRESTRIAL == typeMap[typemapslot].type )
            || (SHIM_TUNER_MULTI_MODE_MASK_CABLE_TERRESTRIAL == typeMap[typemapslot].type )
            || (SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE_TERRESTRIAL == typeMap[typemapslot].type ))
        {
             typeMap[typemapslot].isMultiModeTuner = TRUE;
             /* this variable will be updated after HDIActivateRfFrontEndXt() API call from CORE in case of multi mode tuner */
             typeMap[typemapslot].active_frontend_type = SHIM_INVALID_FE;

             TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Multi mode Tuner: device_no[%d] fd[%d] tunerMask[0x%x]",
                device_no, typeMap[typemapslot].fd,typeMap[typemapslot].type);
        }
        else
        {
            typeMap[typemapslot].isMultiModeTuner = FALSE;
        }

        if (isValidTunerPresent == FALSE)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown/Unsupported Tuner mode");
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"isValidTunerPresent:%d",isValidTunerPresent);

        return isValidTunerPresent;
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        while(tmpModes)
        {

            switch(tmpModes & (bitPos))
            {

#ifdef SAT_FRONTEND_SUPPORTED
                case TUNER_MODE_SAT_DVB_S:
                case TUNER_MODE_SAT_DVB_S2:
#ifdef SHIM_CONFIG_ABS_SUPPORT
                case TUNER_MODE_ABS_S:
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                  if ((gTunerInfo[typemapslot].phy_dev_no != device_no)
                        || ((gTunerInfo[typemapslot].fe_type & FRONTEND_SATELLITE) != FRONTEND_SATELLITE))
                    {
                        UBYTE tunerslot = gTotalSatTuners;
                        gTunerInfo[typemapslot].fd = frontEndFD;
                        gTunerInfo[typemapslot].fe_type|= FRONTEND_SATELLITE;
                        gTunerInfo[typemapslot].active_fe_type = FRONTEND_SATELLITE;
                        gTunerInfo[typemapslot].phy_dev_no= device_no;
                        gTunerInfo[typemapslot].isInserted = TRUE;
                        if(typemapslot>0)
                        {
                            gTunerInfo[typemapslot].satFeIndex  =  gTotalSatTuners;
                        }
                        else
                        {
                            gTunerInfo[typemapslot].satFeIndex ++;
                        }
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                            "SATELLITE tuner: modes[0x%x] device_no[%d] fd[%d] SatIndex[%d]",
                            modes, device_no, gTunerInfo[typemapslot].fd,gTunerInfo[typemapslot].satFeIndex);
                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeSatFESlot(devname);
                            gTunerInfo[typemapslot].isPluggable= bIsUSBType;
                        }
                        SHIMInitializeSatFe(device_no,frontEndFD,modes,tunerslot,devname,bIsUSBType);
                         gTotalSatTuners++;
                        isValidTunerPresent = TRUE;
                    }
                    break;
#endif /* SAT_FRONTEND_SUPPORTED */
#ifdef CABLE_FRONTEND_SUPPORTED
                case TUNER_MODE_CAB_ANNEX_A:
                case TUNER_MODE_CAB_ANNEX_B:
                case TUNER_MODE_CAB_ANNEX_C:
                case TUNER_MODE_CAB_ANNEX_D:
                    if ((gTunerInfo[typemapslot].phy_dev_no != device_no)
                        || ((gTunerInfo[typemapslot].fe_type & FRONTEND_CABLE) != FRONTEND_CABLE))
                    {
                        UBYTE tunerslot = gTotalCableTuners;
                        gTunerInfo[typemapslot].fd = frontEndFD;
                        gTunerInfo[typemapslot].fe_type|= FRONTEND_CABLE;
                        gTunerInfo[typemapslot].active_fe_type = FRONTEND_CABLE;
                        gTunerInfo[typemapslot].phy_dev_no= device_no;
                        gTunerInfo[typemapslot].isInserted = TRUE;
                        if(typemapslot>0)
                        {
                            gTunerInfo[typemapslot].cableFeIndex  =  gTotalCableTuners;
                        }
                        else
                        {
                            gTunerInfo[typemapslot].cableFeIndex ++;
                        }
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                                "CABLE tuner: modes[0x%x] device_no[%d] fd[%d] CABLEindex[%lu]",
                                modes, device_no, gTunerInfo[typemapslot].fd, gTunerInfo[typemapslot].cableFeIndex);
                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeCableFESlot(devname);
                             gTunerInfo[typemapslot].isPluggable= bIsUSBType;
                        }
                        SHIMInitializeCableFe(device_no,frontEndFD,modes,tunerslot,devname,bIsUSBType);
                       gTotalCableTuners++;
                       isValidTunerPresent = TRUE;
                    }
                    break;
#endif /* CABLE_FRONTEND_SUPPORTED */
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
#endif
                case TUNER_MODE_TER_DVB_T:
                case TUNER_MODE_TER_ATSC:
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
#endif
                if ((gTunerInfo[typemapslot].phy_dev_no != device_no)
                        || ((gTunerInfo[typemapslot].fe_type & FRONTEND_TERRISTRIAL) != FRONTEND_TERRISTRIAL))
                    {
                        UBYTE tunerslot = gTotalTerrestrialTuners;
                        gTunerInfo[typemapslot].fd = frontEndFD;
                        gTunerInfo[typemapslot].fe_type|= FRONTEND_TERRISTRIAL;
                        gTunerInfo[typemapslot].active_fe_type = FRONTEND_TERRISTRIAL;
                        gTunerInfo[typemapslot].phy_dev_no= device_no;
                        gTunerInfo[typemapslot].isInserted = TRUE;
                        if(typemapslot>0)
                        {
                            gTunerInfo[typemapslot].TerrFeIndex  =  gTotalTerrestrialTuners;
                        }
                        else
                        {
                            gTunerInfo[typemapslot].TerrFeIndex ++;
                        }
                        if ( gTunerInfo[typemapslot].devicename[0] == '\0')
                        {
                            strcpy(gTunerInfo[typemapslot].devicename,devname);
                        }
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,
                                "TERRESTRIAL tuner: modes[0x%x] device_no[%d] fd[%d] terrestrial index[%lu] devname:%s",
                                modes, device_no, gTunerInfo[typemapslot].fd,
                                gTunerInfo[typemapslot].TerrFeIndex,
                                gTunerInfo[typemapslot].devicename);
                        if ( bIsUSBType )
                        {
                            tunerslot = SHIM_GetFreeTerrFESlot(devname);
                             gTunerInfo[typemapslot].isPluggable= bIsUSBType;
                        }
                        SHIMInitializeTerrestrialFe(device_no, frontEndFD, modes,tunerslot,devname,bIsUSBType);
                        gTotalTerrestrialTuners++;
                        isValidTunerPresent = TRUE;
                    }
                break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                case INVALID_TUNER_MODE:
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Tuner mode not matching, Do next check: tmpModes[0x%x] modes[0x%x] device_no[%d] ",tmpModes, modes, device_no );
                    break;
                default:
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"tuner type not matched, searching for next tuner type!: modes[%#x] device_no[%d] ",
                                modes, device_no );
                    break;
            }
           tmpModes = tmpModes & (~(bitPos));
           bitPos =  bitPos << 1;

        }
        if ((SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE == gTunerInfo[typemapslot].fe_type )
            || (SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_TERRESTRIAL == gTunerInfo[typemapslot].fe_type )
            || (SHIM_TUNER_MULTI_MODE_MASK_CABLE_TERRESTRIAL == gTunerInfo[typemapslot].fe_type )
            || (SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE_TERRESTRIAL == gTunerInfo[typemapslot].fe_type ))
        {
             gTunerInfo[typemapslot].isMultiModeTuner = TRUE;
             gTunerInfo[typemapslot].active_fe_type = FRONTEND_INVALID;
             TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Multi mode Tuner: device_no[%d] fd[%d] tunerMask[0x%x]",
                device_no,gTunerInfo[typemapslot].fd,gTunerInfo[typemapslot].fe_type);
        }
        else
        {
            gTunerInfo[typemapslot].isMultiModeTuner = FALSE;
        }
        if (isValidTunerPresent == FALSE)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown/Unsupported Tuner mode");
        }
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"isValidTunerPresent:%d",isValidTunerPresent);
        return isValidTunerPresent;
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

}


#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
int  SHIM_GetFreeTunermapSlot ( char *devicename )
{
    int mapslot  = -1,count;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(typeMap[count].devicename,devicename) == 0)
            && (FALSE == typeMap[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New device name found %s", devicename);

        /*Looking for fresh unused slot */
        for ( count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;++count )
        {
           if ((typeMap[count].devicename[0] == '\0')
                && (typeMap[count].IsInserted == FALSE))
           {
               mapslot = count;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New slot found for %s mapslot:%d", devicename,mapslot);
               break;
           }
        }
    }

    if ( -1 == mapslot )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;
}
#else
int  SHIM_GetFreeTunermapSlot ( char *devicename )
{
    int mapslot  = -1,count;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gTunerInfo[count].devicename,devicename) == 0)
            && (FALSE == gTunerInfo[count].isInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }
    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New device name found %s", devicename);
        for ( count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;++count )
        {
           if ((gTunerInfo[count].devicename[0] == '\0')
                && (gTunerInfo[count].isInserted== FALSE))
           {
               mapslot = count;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New slot found for %s mapslot:%d", devicename,mapslot);
               break;
           }
        }
    }
    if ( -1 == mapslot )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);
    return mapslot;
}
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef SAT_FRONTEND_SUPPORTED
int  SHIM_GetFreeSatFESlot ( char *devicename )
{
    int mapslot  = -1,count;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gSATFE.TunerDevice[count].devicename,devicename) == 0)
            && (FALSE == gSATFE.TunerDevice[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New device name found %s", devicename);

        /*Looking for fresh unused slot */
        for ( count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;++count )
        {
           if ((gSATFE.TunerDevice[count].devicename[0] == '\0')
                && (gSATFE.TunerDevice[count].IsInserted == FALSE))
           {
               mapslot = count;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New slot found for %s mapslot:%d", devicename,mapslot);
               break;
           }
        }
    }

    if ( -1 == mapslot )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;
}
#endif /* SAT_FRONTEND_SUPPORTED */


#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
int  SHIM_GetFreeTerrFESlot ( char *devicename )
{
    int mapslot  = -1,count;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gTERRFE[count].devicename,devicename) == 0)
            && (FALSE == gTERRFE[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New device name found %s", devicename);

        /*Looking for fresh unused slot */
        for ( count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;++count )
        {
           if ((gTERRFE[count].devicename[0] == '\0')
                && (gTERRFE[count].IsInserted == FALSE))
           {
               mapslot = count;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New slot found for %s mapslot:%d", devicename,mapslot);
               break;
           }
        }
    }

    if ( -1 == mapslot )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;
}
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
int  SHIM_GetFreeCableFESlot ( char *devicename )
{
    int mapslot  = -1,count;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gCABLEFE[count].devicename,devicename) == 0)
            && (FALSE == gCABLEFE[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New device name found %s", devicename);

        /*Looking for fresh unused slot */
        for ( count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;++count )
        {
           if ((gCABLEFE[count].devicename[0] == '\0')
                && (gCABLEFE[count].IsInserted == FALSE))
           {
               mapslot = count;
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"New slot found for %s mapslot:%d", devicename,mapslot);
               break;
           }
        }
    }

    if ( -1 == mapslot )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;
}
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef SAT_FRONTEND_SUPPORTED
int SHIM_GetSatFESlotBydevname ( char *devicename )
{
    int count,mapslot = -1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gSATFE.TunerDevice[count].devicename,devicename) == 0)
            && (TRUE == gSATFE.TunerDevice[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;

}
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
int SHIM_GetTerrFESlotBydevname ( char *devicename )
{
    int count,mapslot = -1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gTERRFE[count].devicename,devicename) == 0)
            && (TRUE == gTERRFE[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;

}

HDI_STATUS SHIM_FreeTerrFEBySlot ( int slot )
{

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"slot: %s", slot);

    gTERRFE[slot].in_use = FALSE;
    gTERRFE[slot].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
    gTERRFE[slot].lock_requested = FALSE;
    gTERRFE[slot].configuredMode = 0; /* configuredMode only updated when the request has made from higher layer */
    gTERRFE[slot].IsInserted = FALSE;
    gTERRFE[slot].fd            = -1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"slot index: %d freed", slot);

    return OK;

}


#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
int SHIM_GetCableFESlotBydevname ( char *devicename )
{
    int count,mapslot = -1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
        if ((strcmp(gCABLEFE[count].devicename,devicename) == 0)
            && (TRUE == gCABLEFE[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;

}
#endif /* CABLE_FRONTEND_SUPPORTED */

int SHIM_GetTypeMapSlotBydevname ( char *devicename )
{
    int count,mapslot = -1;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"devicename: %s", devicename);

    /*First check for the slot which has already used for the same devicename*/
    for (count = 0;count <SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS; ++count)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"searching slot for %s typeMap[%d].devicename:%s Inserted:%d", devicename,count,typeMap[count].devicename,typeMap[count].IsInserted);
        if ((strcmp(typeMap[count].devicename,devicename) == 0)
            && (TRUE == typeMap[count].IsInserted))
        {
            mapslot = count;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
            break;
        }
#else
TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"searching slot for %s gTunerInfo[%d].devicename:%s Inserted:%d", devicename,count,gTunerInfo[count].devicename,gTunerInfo[count].isInserted);
    if ((strcmp(gTunerInfo[count].devicename,devicename) == 0)
      && (TRUE == gTunerInfo[count].isInserted))
    {
        mapslot = count;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Existing slot found for %s mapslot:%d", devicename,mapslot);
        break;
    }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    }

    if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == count )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get slot for %s", devicename);
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"map freeslot index: %d", mapslot);

    return mapslot;

}

HDI_STATUS SHIM_FreeTunerMapBySlot ( int slot )
{
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"slot: %d", slot);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

    typeMap[slot].active_frontend_type    = SHIM_INVALID_FE;
    typeMap[slot].type                           = SHIM_INVALID_FE;
    typeMap[slot].isMultiModeTuner          = FALSE;
    typeMap[slot].indexWithinFEType        = 0;
    typeMap[slot].device_num                 = SHIM_INVALID_FE_INDEX;
    typeMap[slot].fd                              = -1;

    typeMap[slot].IsInserted = FALSE;
#else
    gTunerInfo[slot].active_fe_type          = FRONTEND_INVALID;
    gTunerInfo[slot].fe_type                    = FRONTEND_INVALID;
    gTunerInfo[slot].isMultiModeTuner       = FALSE;
    gTunerInfo[slot].isInserted                 = FALSE;
    gTunerInfo[slot].TerrFeIndex              = -1;
    gTunerInfo[slot].phy_dev_no              = 0xff;
    gTunerInfo[slot].fd                             = -1;

#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"slot index: %d freed", slot);

    return OK;

}



inline void SHIM_IsMultiModeTuner( bool *pisMultiModeTunerPresent )
{
   int frontend_index;

    for(frontend_index = 0; frontend_index < gTotalTuners; frontend_index++)
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        *pisMultiModeTunerPresent = typeMap[frontend_index].isMultiModeTuner;
#else
    *pisMultiModeTunerPresent = gTunerInfo[frontend_index].isMultiModeTuner;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        if (*pisMultiModeTunerPresent == TRUE)
        {
            TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_LOW, "MultiMode Tuner is Present!!");

            break;
        }
    }

    return;
}

int SHIM_GetFDByMapSlot ( int slot )
{
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    return typeMap[slot].fd;
#else
    return gTunerInfo[slot].fd;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
}

int SHIM_GetFDByXconnNum ( XCONNECTION xconn,BOOLEAN IsDummy )
{
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    int count,xconcount;
#endif

     TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "XCONN:%d",xconn);

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    /*Search for cable tuner for the xconnection number*/
    for(count  = 0;count < gTotalTerrestrialTuners;++count )
    {
        for (xconcount = 0;xconcount <MAX_TUNER_XCONNECTIONS;++xconcount )
         {
                if ( FALSE == IsDummy )
                {
                    if ( gTERRFE[count].xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return TERR fd :%d",gTERRFE[count].fd);
                        return gTERRFE[count].fd;
                    }
                }
                else
                {
                    if ( gTERRFE[count].dummy_xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return TERR fd :%d",gTERRFE[count].fd);
                        return gTERRFE[count].fd;
                    }
                }
          }
     }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef SAT_FRONTEND_SUPPORTED
    /*Search for satellite tuner for the xconnection number*/
    for(count  = 0;count < gTotalSatTuners;++count )
    {
        for (xconcount = 0;xconcount <MAX_TUNER_XCONNECTIONS;++xconcount )
         {
                if ( FALSE == IsDummy )
                {
                    if ( gSATFE.TunerDevice[count ].xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return SAT fd :%d",gSATFE.TunerDevice[count ].fd);
                        return gSATFE.TunerDevice[count ].fd;
                    }
                }
                else
                 {
                    if ( gSATFE.TunerDevice[count ].dummy_xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return SAT fd :%d",gSATFE.TunerDevice[count ].fd);
                        return gSATFE.TunerDevice[count ].fd;
                    }
                 }
          }
     }
#endif /* SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    /*Search for cable tuner for the xconnection number*/
    for(count  = 0;count < gTotalCableTuners;++count )
    {
        for (xconcount = 0;xconcount <MAX_TUNER_XCONNECTIONS;++xconcount )
         {
                if ( FALSE == IsDummy )
                {
                    if ( gCABLEFE[count].xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return CABLE fd :%d",gCABLEFE[count ].fd);
                        return gCABLEFE[count].fd;
                    }
                }
                else
                {
                    if ( gCABLEFE[count].dummy_xconnection[xconcount] == xconn )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "return CABLE fd :%d",gCABLEFE[count ].fd);
                        return gCABLEFE[count].fd;
                    }
                 }
          }
     }
#endif /* CABLE_FRONTEND_SUPPORTED */

     TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "failed to match xconn to tuner fd");

    return -1;
}


int SHIM_FirstGetXconnByFD ( int  fd,BOOLEAN IsDummy )
{
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    int count;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
    XCONNECTION xconn = XCONNECTION_INVALID;

     TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "fd :%d IsDummy:%d",IsDummy);

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    /*Search for cable tuner for the xconnection number*/
    for(count  = 0;count < gTotalTerrestrialTuners;++count )
    {
            if ( (gTERRFE[count].fd == fd) && gTERRFE[count].in_use )
            {
                if ( FALSE == IsDummy )
                {
                    xconn = gTERRFE[count].xconnection[0];
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "xconn:%u",xconn);
                }
                else
                {
                    xconn = gTERRFE[count].dummy_xconnection[0];
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "dummy xconn :%u",xconn);
                }
            }
     }

    if ( count ==  gTotalTerrestrialTuners)
    {
       TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Terrestrial Not able to find xconn for fd :%d",fd);
    }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

     TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "xconn :%u",xconn);

    return xconn;

}

/*TODO: Need to handle for multiple xconnection*/
XCONNECTION SHIM_GetFreeDummyXconnetion (void)
{
   static XCONNECTION   dxconn = SHIM_DUMMY_XCONN_START - 1;
   int xcon_index = 0;
   uint32_t mask = 0xFF;

   TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "");

    while(1)
    {
        if ( dxconn == SHIM_DUMMY_XCONN_END )
        {
            dxconn = SHIM_DUMMY_XCONN_START;
        }
        else
        {
             ++dxconn;   /*  dummy xconnection shall be incremented from SHIM_DUMMY_XCONN_START to SHIM_DUMMY_XCONN_END and looped once the end is reached */
        }
        xcon_index = mask & dxconn;
        if(dummy_xcon_array[xcon_index] == 0)
        {
           dummy_xcon_array[xcon_index] = 1;
           break;
        }
    }

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "dxconn:%x",dxconn);
    return dxconn;
}



XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,
                                               DEVICE_NO prod_device,
                                               XCONNECTION xconnection )
{
    XCONNECTION dxconn  = XCONNECTION_INVALID;
#if defined(TERRESTRIAL_FRONTEND_SUPPORTED) || defined(SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES)
    int count;
#endif

   TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, " Original xconnection = %d", xconnection);

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
        if ( (PDT_MEMORYFRONTEND == devtype) &&
            (MemoryFEDevice[prod_device].in_use == TRUE) )
        {
            for ( count = 0; count < MemoryFEDevice[prod_device].num_shares; ++count)
            {

                if ( MemoryFEDevice[prod_device].xconnection[count] == xconnection )
                {
                    dxconn  = MemoryFEDevice[prod_device].dummy_xconnection;
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Found dummy xconnection:%u for org xconnection :%u",dxconn,xconnection);
                    break;
                }
            }

            if( count == MemoryFEDevice[prod_device].num_shares)
            {
                 TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, " Seems invalid xconnection is passed --> %d ", xconnection);
            }

        }
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    if ( (PDT_DTTVFRONTEND == devtype) &&
        gTERRFE[prod_device].in_use )
    {
        for ( count = 0; count < gTERRFE[prod_device].num_shares; ++count)
        {
            if ( gTERRFE[prod_device].xconnection[count] == xconnection )
            {
                dxconn  = gTERRFE[prod_device].dummy_xconnection[count];
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Found dummy xconnection:%u for org xconnection :%u",dxconn,xconnection);
                break;
            }
        }
    }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */


    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Dummy xconnection = %x ",dxconn);

   return dxconn;
}

XCONNECTION    SHIM_GetOrgXconnByDummyXconn(XCONNECTION xcon)
{
    int fd;
    int typeIndex;
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    int count;
#endif
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    FRONTEND_TYPE type;
#else
    FRONTEND_TYPE_EX type;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "xcon:%u",xcon);

        fd = SHIM_GetFDByXconnNum(xcon,TRUE);

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        getTypeByFD(fd, &typeIndex, &type);
#else
        getTypeByFD( fd, &typeIndex, &type);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

        switch( type )
        {
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            case SHIM_TERRESTRIAL_FE:
#else
        case FRONTEND_TERRISTRIAL:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            {
                for (count = 0;count <MAX_TUNER_XCONNECTIONS;++count)
                {
                    if ( XCONNECTION_INVALID != gTERRFE[typeIndex].xconnection[count])
                    {
                        if ( gTERRFE[typeIndex].fd == fd )
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "xcon:%u",gTERRFE[typeIndex].xconnection[count]);
                            return gTERRFE[typeIndex].xconnection[count];
                        }
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_WARNING,"Invalid xconnection for TERR found typeIndex:%d count:%d",typeIndex,count);
                    }
                }
            }
                 break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
#ifdef SAT_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            case SHIM_SATELLITE_FE:
#else
        case FRONTEND_SATELLITE:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            {
                for (count = 0;count <MAX_TUNER_XCONNECTIONS;++count)
                {
                    if ( XCONNECTION_INVALID != gSATFE.TunerDevice[typeIndex].xconnection[count])
                    {
                        if ( gSATFE.TunerDevice[typeIndex].fd == fd )
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "xcon:%u",gSATFE.TunerDevice[typeIndex].xconnection[count]);
                            return gSATFE.TunerDevice[typeIndex].xconnection[count];
                        }
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_WARNING,"Invalid xconnection for TERR found typeIndex:%d count:%d",typeIndex,count);
                    }
                }
            }
                 break;
#endif /* SAT_FRONTEND_SUPPORTED */
#ifdef CABLE_FRONTEND_SUPPORTED
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            case SHIM_CABLE_FE:
#else
        case FRONTEND_CABLE:
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            {
                for (count = 0;count <MAX_TUNER_XCONNECTIONS;++count)
                {
                    if ( XCONNECTION_INVALID != gCABLEFE[typeIndex].xconnection[count])
                    {
                        if ( gCABLEFE[typeIndex].fd == fd )
                        {
                            TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "xcon:%u",gCABLEFE[typeIndex].xconnection[count]);
                            return gCABLEFE[typeIndex].xconnection[count];
                        }
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_WARNING,"Invalid xconnection for TERR found typeIndex:%d count:%d",typeIndex,count);
                    }
                }
            }
                 break;
#endif /* CABLE_FRONTEND_SUPPORTED */
            default:
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"Invalid FE Type type:%d",type);
            }
            break;
        }

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "XCONNECTION_INVALID returned");

    return XCONNECTION_INVALID;
}


BOOLEAN SHIM_IsDeviceInserted ( DEVICE_NO device_no,RF_FRONT_ENDS front_end)
{
    BOOLEAN bIsPresent = TRUE;

       TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "device_no:%d front_end:%d",device_no,front_end);

    switch ( front_end )
    {
#ifdef SAT_FRONTEND_SUPPORTED
        case SATELLITE:
        {
            if ( !gSATFE.TunerDevice[device_no].IsInserted )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Satellite-FE device %d not Inserted.", (int)device_no);
                bIsPresent = FALSE;
            }
        }
            break;
#endif /* SAT_FRONTEND_SUPPORTED */
#ifdef CABLE_FRONTEND_SUPPORTED
        case CABLE:
        {
            if ( !gCABLEFE[device_no].IsInserted )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Cable-FE device %d not Inserted.", (int)device_no);
                bIsPresent = FALSE;
            }
        }
            break;
#endif /* CABLE_FRONTEND_SUPPORTED */
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
        case TERRESTRIAL:
        {
            if ( !gTERRFE[device_no].IsInserted )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terrestrial-FE device %d not Inserted.", (int)device_no);
                bIsPresent = FALSE;
            }
        }
            break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
        case MEMORY:
        case IP:
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Memory/IP FrontEnd  Inserted");
            bIsPresent = TRUE;
        }
            break;
        default:
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Front End Type Inserted");
            bIsPresent = FALSE;
        }
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"FrontEnd Device type:%d device no:%d Present:%d", front_end,(int)device_no,bIsPresent);
    return bIsPresent;
}

HDI_STATUS SHIMDeactivateRfFrontEndXt(XCONNECTION xconnection,
        RF_FRONT_ENDS front_end,
        DEVICE_NO dev_no)
{
     int device_no=-1;
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
    UBYTE os_err=OS_NO_ERR;
    char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
#endif
#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED)
    int xconnection_index =0;
#endif

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    XCONNECTION dummy_xconnection = XCONNECTION_INVALID;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

    HDI_STATUS retval = NOT_OK;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection :%d, Frontend :%d, DeviceNo :%d",xconnection,front_end,device_no);

#ifndef SAT_FRONTEND_SUPPORTED
    /* If satellite front-end is not defined, return HARDWARE_RESTRICTION */
    if (front_end == SATELLITE )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Request for SATELLITE frontend when satellite frontend is not supported");
        return HARDWARE_RESTRICTION;
    }
#endif

#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return HARDWARE_RESTRICTION */
    if (front_end == CABLE)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Request for CABLE frontend when cable frontend is not supported");
        return HARDWARE_RESTRICTION;
    }
#endif

#ifndef TERRESTRIAL_FRONTEND_SUPPORTED
    if (front_end == TERRESTRIAL)
    {
        /* Currently terrestrial front-end is not supported, return HARDWARE_RESTRICTION */
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Currently there is no support for TERRESTRIAL frontend");
        return HARDWARE_RESTRICTION;
    }
#endif
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no = dev_no;
#else
    device_no=SHIM_GetRfDeviceNum(dev_no,front_end);
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#ifdef SAT_FRONTEND_SUPPORTED
    if (front_end == SATELLITE)
    {
        /* Verify if a valid device has been passed */
        if (device_no >= (DEVICE_NO)gTotalSatTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return  PARAMETER_ERROR;
        }

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            if (gSATFE.TunerDevice[device_no].in_use)
            {
                /* Look for the matching xconnection */
                for(xconnection_index=0; xconnection_index < gSATFE.TunerDevice[device_no].num_shares; xconnection_index++)
                {
                    if(gSATFE.TunerDevice[device_no].xconnection[xconnection_index] == xconnection)
                    {
                        /* Move the remainder of xconnections down in the array */
                        while(xconnection_index < gSATFE.TunerDevice[device_no].num_shares)
                        {
                            gSATFE.TunerDevice[device_no].xconnection[xconnection_index] = gSATFE.TunerDevice[device_no].xconnection[xconnection_index+1];
                            xconnection_index++;
                        }
                        /* Reset the last xConn index to -1 */
                        gSATFE.TunerDevice[device_no].xconnection[xconnection_index] = -1;
                        /* Decrement the number of shares */
                        gSATFE.TunerDevice[device_no].num_shares--;
                        break;
                    }
                }

                /* If the tuner is no longer shared/used by any XConn, deactivate the device */
                if(gSATFE.TunerDevice[device_no].num_shares == 0)
                {
                    gSATFE.TunerDevice[device_no].in_use = FALSE;
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
                    gSATFE.TunerDevice[device_no].requestTimeInMSec = TUNER_POLL_INFINITE_TIMEOUT;
#else
                    gSATFE.TunerDevice[device_no].requestTime = (time_t)-1;
#endif
#ifndef          SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
                    if(gTunerInfo[dev_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                    {
                        memset(buffer,0,sizeof(buffer));
                        sprintf(buffer,"%d#%s %d", gSATFE.TunerDevice[device_no].fd, DEACTIVATE_MULTI_MODE_TUNER,gSATFE.TunerDevice[device_no].bIsPluggable);

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before deactivate tuner_sync_sem-Sat device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        typeMap[device_no].active_frontend_type = SHIM_INVALID_FE;
#else
                        gTunerInfo[dev_no].active_fe_type    =   FRONTEND_INVALID;
#endif

                        gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;

                        /* Release the semaphore */
                        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                            retval= NOT_OK;
                        }

                        write(gtunerWriteFifoFd,buffer,strlen(buffer));

                        OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                            retval=NOT_OK;
                        }

                        /* Take semaphore to protect concurrent access to the global datastructures  */
                        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
                            retval =  NOT_OK;
                        }

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after deactivate tuner_sync_sem-Sat device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
                    }

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Sat-FE device %d is now Deactivated",device_no);
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Sat-FE device %d still has some attachments %d",device_no,gSATFE.TunerDevice[device_no].num_shares);
                }
                retval = OK;
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat-FE device %d was not Activated",device_no);
                retval = NOT_OK;
            }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                retval= NOT_OK;
            }
        }
    }
#endif /*SAT_FRONTEND_SUPPORTED */

#ifdef CABLE_FRONTEND_SUPPORTED
    if(front_end == CABLE)
    {
        /* Verify if a valid device has been passed */
        if(device_no >= (DEVICE_NO)gTotalCableTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
            return  PARAMETER_ERROR;
        }

        if (gCABLEFE[device_no].in_use == FALSE)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"cable not in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
            return NOT_OK;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CABLE FE Xconnection :%u, Frontend :%u, DeviceNo :%u",xconnection,front_end,device_no);

        /* Take semaphore to protect concurrent access to the global datastructures  */
        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_no: %d gCABLEFE[device_no].in_use: %d ", device_no, gCABLEFE[device_no].in_use);

            /* Check if the device was active or not */
            if(gCABLEFE[device_no].in_use)
            {
                /* Look for a matching XConnection */
                for(xconnection_index=0; xconnection_index < gCABLEFE[device_no].num_shares; xconnection_index++)
                {
                    if(gCABLEFE[device_no].xconnection[xconnection_index] == xconnection)
                    {
                        gCABLEFE[device_no].num_shares--;
                        /* Move the remainder of xconnections down in the array */
                        while(xconnection_index < gCABLEFE[device_no].num_shares)
                        {
                            gCABLEFE[device_no].xconnection[xconnection_index] = gCABLEFE[device_no].xconnection[xconnection_index+1];
                            xconnection_index++;
                        }

                        /* Final array element will always be -1 as we are removing an xconnection */
                        gCABLEFE[device_no].xconnection[xconnection_index] = -1;
                        break; /* i would probably get us out of this loop anyway */
                    }
                }

                /* If the tuner is no longer shared/used by any XConn, deactivate the device */
                if(gCABLEFE[device_no].num_shares == 0)
                {
                    gCABLEFE[device_no].in_use = FALSE;

#ifndef          SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
                                        if(gTunerInfo[dev_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                    {
                        memset(buffer,0,sizeof(buffer));
                        sprintf(buffer,"%d#%s %d", gCABLEFE[device_no].fd, DEACTIVATE_MULTI_MODE_TUNER,gCABLEFE[device_no].bIsPluggable);

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before deactivate tuner_sync_sem- CABLE device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        typeMap[device_no].active_frontend_type = SHIM_INVALID_FE;
#else
                                        gTunerInfo[dev_no].active_fe_type = FRONTEND_INVALID;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                        gCABLEFE[device_no].lock_status = CABLE_FRONT_END_NOT_LOCKED;

                        /* Release the semaphore */
                        os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                            retval= NOT_OK;
                        }

                        write(gtunerWriteFifoFd,buffer,strlen(buffer));

                        OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                            retval=NOT_OK;
                        }

                        /* Take semaphore to protect concurrent access to the global datastructures  */
                        OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
                            retval =  NOT_OK;
                        }

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after deactivate tuner_sync_sem-CABLE device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
                    }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE device %d is now Deactivated DualModeTuner[%d]",device_no, typeMap[device_no].isMultiModeTuner);
#else
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE device %d is now Deactivated DualModeTuner[%d]",device_no, gTunerInfo[dev_no].isMultiModeTuner);
#endif
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable-FE device %d still has some attachments %d",device_no,gCABLEFE[device_no].num_shares);
                }
                retval = OK;
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Cable-FE device %d was not Activated",device_no);
                retval = NOT_OK;
            }

             if( OS_NO_ERR == os_err )
             {
                /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
                    retval= NOT_OK;
                }
            }
        }
    }
#endif /* CABLE_FRONTEND_SUPPORTED */

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    if(front_end == TERRESTRIAL)
    {
        if(device_no >= (DEVICE_NO)gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist", (int)device_no);
            return  PARAMETER_ERROR;
        }

        if (gTERRFE[device_no].in_use == FALSE)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Terr not in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
            return NOT_OK;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TERRESTRIAL FE Xconnection :%u, Frontend :%u, DeviceNo :%u",xconnection,front_end,device_no);

        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
            retval =  NOT_OK;
        }
        else
        {
            if(gTERRFE[device_no].in_use)
            {
                 dummy_xconnection = gTERRFE[device_no].dummy_xconnection[0];

                /* Look for the matching xconnection */
                //SAJITH TBD            for(xconnection_index=0; xconnection_index < gSatFeStatusTab[hdi_tuners[front_end][device_no]].num_shares; xconnection_index++)
                for(xconnection_index=0; xconnection_index < gTERRFE[device_no].num_shares; xconnection_index++)
                {
                    if(gTERRFE[device_no].xconnection[xconnection_index] == xconnection)
                    {
                        /* Move the remainder of xconnections down in the array */
                        while(xconnection_index < gTERRFE[device_no].num_shares)
                        {
                            if ( xconnection_index < (MAX_TUNER_XCONNECTIONS - 1) )
                            {
                                gTERRFE[device_no].xconnection[xconnection_index] = gTERRFE[device_no].xconnection[xconnection_index+1];
                                gTERRFE[device_no].xconnection[xconnection_index + 1] = -1;
#ifdef SHIM_USB_TUNER_SUPPORT
                                if ( TRUE == gTERRFE[device_no].bIsPluggable )
                                {
                                    gTERRFE[device_no].dummy_xconnection[xconnection_index] = gTERRFE[device_no].dummy_xconnection[xconnection_index + 1];
                                    gTERRFE[device_no].dummy_xconnection[xconnection_index + 1] = XCONNECTION_INVALID;
                                }
#endif /* SHIM_USB_TUNER_SUPPORT */
                            }
                            else
                             {
                                dummy_xconnection = gTERRFE[device_no].dummy_xconnection[xconnection_index ];
                                gTERRFE[device_no].xconnection[xconnection_index] = -1;
#ifdef SHIM_USB_TUNER_SUPPORT
                                gTERRFE[device_no].dummy_xconnection[xconnection_index ] = XCONNECTION_INVALID;
#endif /* SHIM_USB_TUNER_SUPPORT */
                             }

                            xconnection_index++;
                        }
                        /* Final array element will always be -1 as we are removing an xconnection */
/*                        gTERRFE[device_no].xconnection[MAX_TUNER_XCONNECTIONS-1] = -1; */
                        gTERRFE[device_no].num_shares--;
                        break; /* i would probably get us out of this loop anyway */
                    }
                }

                if(gTERRFE[device_no].num_shares == 0)
                {
                    gTERRFE[device_no].in_use = FALSE;


                     /*Only one xconnection for MS is needed to initiated pump the data to the tschannel, if multiple xconnection
                     is used for the same device than for each dummy xconnection the HDI2MSCloseItem should be called*/
#ifdef SHIM_USB_TUNER_SUPPORT
                    if ( TRUE == gTERRFE[device_no].bIsPluggable )
                    {
                        retval = HDI2MSCloseItem(dummy_xconnection);
                        if ( OK != retval )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSCloseItem failed for conn :%u",dummy_xconnection);
                        }
                        SHIM_FreeDummyXconnection(dummy_xconnection);
                       gTERRFE[device_no].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                    }
#endif /* SHIM_USB_TUNER_SUPPORT */

#ifndef          SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                    if(typeMap[device_no].isMultiModeTuner == TRUE)
#else
                                if(gTunerInfo[dev_no].isMultiModeTuner==TRUE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                    {
                        memset(buffer,0,sizeof(buffer));

                        sprintf(buffer,"%d#%s %d", gTERRFE[device_no].fd, DEACTIVATE_MULTI_MODE_TUNER,gTERRFE[device_no].bIsPluggable);

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"Before tuner_sync_sem- deactivate TERR device %d write-fifoFD[%d]",
                            device_no, gtunerWriteFifoFd);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                         typeMap[device_no].active_frontend_type = SHIM_INVALID_FE;
#else
                                           gTunerInfo[dev_no].active_fe_type = FRONTEND_INVALID;
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

                        os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d",os_err);
                            retval= NOT_OK;
                        }

                        write(gtunerWriteFifoFd,buffer,strlen(buffer));

                        OSSemPend(g_SHIM_multi_mode_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                            retval=NOT_OK;
                        }

                        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                        if( OS_NO_ERR != os_err )
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d",os_err);
                            retval =  NOT_OK;
                        }

                          gTERRFE[device_no].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;

                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"after deactivate tuner_sync_sem-TERR device %d write-fifoFD[%d]", device_no,gtunerWriteFifoFd);
                    }

                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE device %d is now Deactivated", (int)device_no);
                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE device %d still has attachments", (int)device_no);
                    }
                    retval = OK;
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terr-FE device %d is not Activated", (int)device_no);
                    retval = NOT_OK;
                }

                if( OS_NO_ERR == os_err )
                {
                    os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                        retval= NOT_OK;
                    }
                }
            }
    }
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef IP_FRONTEND_SUPPORTED
            if(front_end == IP)
            {
                retval = SHIMDeactivateIPFrontEnd(xconnection,device_no);
                if(retval != OK)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMDeactivateIPFrontEnd failed for device no = %d and xconn = %d", device_no, xconnection);
                }
            }
#endif /* IP_FRONTEND_SUPPORTED */
#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
             if(front_end == MEMORY)
             {
                      /* Verify if a valid device has been passed */
                      if(device_no >= (DEVICE_NO)SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES)
                      {
                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device no %d passed as argument",device_no);
                          return  PARAMETER_ERROR;
                      }

                      if (MemoryFEDevice[device_no].in_use == FALSE)
                      {
                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Memory FE not in use! Xconnection  :%d, DeviceNo :%d",xconnection,device_no);
                          return NOT_OK;
                      }

                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Memory FE Xconnection :%u, Frontend :%u, DeviceNo :%u",xconnection,front_end,device_no);

                      if(MemoryFEDevice[device_no].in_use)
                      {
                             /* Look for a matching XConnection */
                             for(xconnection_index=0; xconnection_index < MemoryFEDevice[device_no].num_shares; xconnection_index++)
                             {
                                 if(MemoryFEDevice[device_no].xconnection[xconnection_index] == xconnection)
                                 {
                                     MemoryFEDevice[device_no].num_shares--;
                                     /* Move the remainder of xconnections down in the array */
                                     while(xconnection_index < MemoryFEDevice[device_no].num_shares)
                                     {
                                         MemoryFEDevice[device_no].xconnection[xconnection_index] = MemoryFEDevice[device_no].xconnection[xconnection_index+1];
                                         xconnection_index++;
                                     }

                                     /* Final array element will always be -1 as we are removing an xconnection */
                                     MemoryFEDevice[device_no].xconnection[xconnection_index] = -1;
                                     break; /* i would probably get us out of this loop anyway */
                                 }
                             }

                             /* If the tuner is no longer shared/used by any XConn, deactivate the device */
                             if(MemoryFEDevice[device_no].num_shares == 0)
                             {

                                SHIM_FreeDummyXconnection(MemoryFEDevice[device_no].dummy_xconnection);
                                MemoryFEDevice[device_no].in_use = FALSE;
                                MemoryFEDevice[device_no].dummy_xconnection = 0;

                             }
                              else
                              {
                                  TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Memory-FE device %d still has attachments", (int)device_no);
                              }
                              retval = OK;
                      }
             }
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",retval);
    return retval;
}

void SHIM_FreeDummyXconnection(XCONNECTION dummy_xconnection)
{
        int xcon_index;
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, " dummy_xconnection = %d",dummy_xconnection);
        xcon_index = 0xFF & dummy_xconnection;
        dummy_xcon_array[xcon_index] = 0;
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, " dummy_xconnection xcon_index = %d", xcon_index );
        return;
}

OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
       OS_STATUS   os_status;
#ifdef SHIM_GENIE_TOOL_SUPPORT
    if(isgenie)
    {
        /*Do Nothing */
    }
    else
#endif  /* */
    {   /* In Normal Scenario Post to Core */
        os_status = OSQPostToCore(event, payload, payload_size);
    }
    return os_status;
}

/******************************************************************************
 * Function:    HDISHIM_GetDiseqcLength
 * Inputs:      None
 * Ouputs:      None
 * Returns:     USHORT
 * Description: Function to get the diseqc comment length.
 ******************************************************************************/
USHORT HDISHIM_GetDiseqcLength(void)
{
    return DISEQ_COMMAND_LEN;
}


