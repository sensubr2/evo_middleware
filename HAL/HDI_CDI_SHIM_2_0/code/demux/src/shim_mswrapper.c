/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_mswrapper.c
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Implementation of MS Wrapper
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] Version 1.17*/
/*CQ=>ULive00670965: Video freeze observed while performing RB Playback & playback of recorded content crashes-version 1.29*/
/* CQ=> ULive00692978 - Demux code error handling v1.37*/
/*CQ=>ULive00776442 :[SATMIG]:Pressing back key on recording playback (Multiple times) , it takes to the start to the playback event.-v1.59*/
/*CQ=>ULive00794383 - Porting Mediashare changes from SHIM MNT v1.48.3 to SHIM Main v1.67*/
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00864638-Changing the url path name for Mediashare as per the MS change. v1.75*/
/*CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89 */
/*CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95*/
/*CQ=>ULive00970911 - ABR Chunk loss error handling v2.06*/
/*Changes done to remove warning. Prototype for COREGetProducerDevInfo added - v2.07 */
/*CQ=>Ulive00966039 - [Footprint] Overnight Recording : Missing Recording and partial recordings in Planner (CLONE of ULive00888826) v2.08 */
/*CQ=>ULive00970911-ABR Chunk loss error handling v2.09*/
/*CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10 */
/*CQ=>ULive00987219 - Adding support for IP Diagnostic informations v2.13*/
/*CQ=>ULive00984591 - SHIM needs to handle MS_STATUS_NO_SPACE_ON_DISK status and notify RESOURCE_ERROR to Core v2.16 */
/*CQ=>ULive00998993 - NonTS playback not working v2.34*/
/*CQ=>ULive01132067 - Support for buffer underflow and overflow notification in nonts playback v2.41,v2.43
CQ=>ULive01137027 - remove misleading loglevels v2.45*/
/*CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50 */
/*CQ=>ULive01143732 - Asynchronous prepareitem for NONTS playback. v2.51*/
/*CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53 */
/*CQ=>ULive01148348 - CLONE of 1142430: [IN] Unable to playback any content after removing and re-inserting the Ethernet cable during the  ... -v2.54*/
/*CQ=>ULive01137606 - Handling of REMUX RESET request in SHIM for BDL feature v2.59 */
/*CQ=>ULive01253333 - Add new swconfig file,folder and resolve issues seen during Integration for GET 7230 IP/Cable platforms - v2.60 */
/*CQ=>ULive01148353-CLONE of 1142430: [IN] Unable to playback any content after removing and re-inserting the Ethernet cable during the  ... -v2.61*/
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */
/*CQ=>ULive01137606 - Handling of REMUX RESET request in SHIM for BDL feature v2.63 */
/*CQ=>ULive01256321 - Implementing Getduration SHIM Interface v2.65*/
/*CQ=>ULive01262380-[Non-Ts]- Unable to playback MP4 after trying to playback an AVI asset. v2.73*/
/*CQ=>ULive01148353-CLONE of 1142430: [IN] Unable to playback any content after removing and re-inserting the Ethernet cable during the  ... v2.79*/
/*CQ=>ULive01277328 - Passing separate flag to MS to control the new file creation in various PVR scenarios v2.90*/
/*CQ=>ULive00992595 - Pause operaton doesnt work as expected when there is a chunk loss CI_226_v2.98*/
/*CQ=>ULive01285736 - CLONE of 1285724: Box got hung after pressing rewind on IP service when there is no ethernet connected. CI_226_v2.98*/
/*CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227  */
/*CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.13_CI_242*/
/*CQ=>ULive01461492 - SHIM2.0 changes to provide DRM support for ABR streaming - vCI_262 */
/*CQ=>ULive01469267 - [NDS][IP][MF] On Removal of the signal feed, Technical OSD is not displayed, instead Last video frame is displayed. - vCI_262 */
/*CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_291*/
/*CQ=>ULive01492945 - Map MS_STATUS_MDI_ERROR to READ_ERROR (HDI) for MRDVR - CI_295 ,CI_296 */
/*CQ=>ULive01497154 - Added new API to control all the segments of LED digits. vCI_306 */
/*CQ=>ULive01476542 - SHIM2.0 changes to support OTT VOD Playback - CI_314*/
/*CQ=>ULive01295680 - [Stress Test] AV loss is observed in all Channels with <Channel zap - 15 secs, pause - 10 secs, play, channel change> scenario -vCI_326*/
/*CQ=>ULive01735635 - Map WRITE_ERROR and post HDI_EV_FILE_ERROR_XT to Core coming from MS - CI_363 */
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*CQ=>ULive01744249 - CLONE of 1744143: MS notifications for Invalid xconnections shall be discarded CI_377 */
/*CQ=>ULive01745809 - Fix for SHIM not passing DRM license identifier  - CI_379 */
/*CQ=>ULive01748498 -  The HDI2MS Session shall be freed up by SHIM, if MS_OpenItem() fails CI_381  */
/*CQ=>ULive01748487-SHIM shall notify MS_STATUS_FILE_READ_ERROR to core for playback xconnection CI_381
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387,CI_396
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01754396-CLONE of 1750465: [OTT DRM] - VOD playback will not resume when tuned back from Live Service. CI_398
CQ=>ULive01913053 - Transcoding to disk support in SHIM CI_401,CI_402
CQ=>ULive01908116-Transcoding Error Handling Support CI_406,CI_407
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
CQ=> ULive01926918=>CLONE of 1908116: Transcoding Error Handling Support CI_417
CQ=>ULive01920197 - Handling rasp overflow event from MS CI_417
CQ=> ULive01920597=>[MW_CompQC_DRM VOD HEP] - Selecting 'Replay' for EOF during purchased VOD playback shown twice CI_421
CQ=>ULive01714214 - warning removal and compilation issues CI_423
CQ=>Changes to handle MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED error from MS - CI_425
CQ=>ULive01932505 - Changes required to call PrepareItem with License Identifier for Smooth Streaming case - CI_425
CQ=>ULive01932764 The STB doesn’t respond to any key press after trying to playback from review buffer / recorded file from planner CI_426
CQ=>Changes to handle MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED error from MS - cq used ULive01932505 - CI_432
CQ=> ULive01943783 - Resolve the SHIM warnings - CI_441
CQ=>ULive01941388 - Changes to allow set position before Route in OTT Live - CI_443
ULive01950713 - Update the Values of Session information while starting MSS - CI_449
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
CQ=>ULive02069027 - handling the MS error - CI 456
CQ=>ULive02073252 - Allow Setposition call even if MS Item is not prepared for transcoding. CI_459
CQ=>ULive02078385 - Handling MDI_ERROR for transcoding playback CI_461
CQ=>ULive02085192 - CLONE of 1954086:[SHIM] API Get Position from position origin CI_467
CQ=>ULive02208141 - US5284-Playback implementation for DRM to Disk live streaming CI_486
CQ=>ULive02216821 - Audio encoder capabilities not returned properly CI_487
CQ=>ULive02244361 - Composites are not coming back after interruption/close of the media player. CI_521
CQ=>ULive02344673 - SHIM changes for notifying BUFFER_UNDERFLOW to CORE on receiving DECODER_STARVATION from MS. CI_530
CQ=> ULive02367329-Network jitter Error Handling for live streaming CI-538
CQ=>ULive02374801 - CLONE of 2323264: 'Transferred icon not updated' for successfully transferred content CI_542
ULIVE02379521-CLONE of 2377580: PDL Playback on MGW Box CI_550
CQ=>ULIVE02381759 - CLONE of 2379268: Requirement to add RB streaming support
CQ=>ULive02392940-Changes for enabling recorded content streaming to CD CI_587
CQ=>ULive02394698-CLONE of 2394461: Transcoding Support for DRM content CI_587
US92401 =>DRM2Disk error handling: EPG hung observed when failure occus during configuration of playback item
*/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include <stdlib.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "common.h"
#include "hx_vcr.h"
#include "ms.h"
#include "clocksync.h"
#include "hdidemux.h"
#include "hdishim_demux.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#include "hdiipstr.h"
#include "shim_ip_fe.h"
#endif
#include "shim_mswrapper.h"
#include "hdicore.h"
#include "hdivideo.h"
#include "shim_video_out.h"
#include "hdiipstr.h"
#include "shim_debug.h"
#include "shim_clocksync.h"
#ifdef USE_XINIT
#include"xinit.h"
#endif
#include "hdiusrio.h"
#ifdef SHIM_TRANSCODING_FEATURE
#include "hdishim_transcoder.h"
#endif /* SHIM_TRANSCODING_FEATURE */
#include "hdishim_common.h"
#include "hdishim_pvr.h"
#ifdef SHIM_USB_TUNER_SUPPORT
#include "usbtuner.h"
#endif /* SHIM_USB_TUNER_SUPPORT */


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(MS_SHIM)
XDEBUG_DEFINE_FILE("shim_mswrapper.c", MS_SHIM)
static const char *shim_ver = "MS_SHIM 2.0";
SHIM_XDebugLog(ms,MS_SHIM)
#endif

#if ( defined(SHIM_IP_UDP_VOD_PLAYBACK) && !defined(SHIM_IP_REFACTORING))
#define MS_XCON_TYPE_UDP_CLIENT MS_XCON_TYPE_IP_CLIENT_VOD
#endif /* defined(SHIM_IP_UDP_VOD_PLAYBACK) && !defined(SHIM_IP_REFACTORING) */

#define SESSION_INFO_LOCK_TIMEOUT (0)//(20)
#define SHIM_MS_NORMAL_SPEED 1000 /* normal playback speed*/

/* Holds information about the various hdi2ms sessions active */
SHIM_HDI2MS_SESSION_INFO hdi2ms_session_info[SHIM_MAX_HDI2MS_XCONNECTIONS];

extern MemoryFrontEndDevice MemoryFEDevice[];
/* Since, the HDI2MS_SESSION_INFO could be accessed from different threads,
   we use a semaphore to lock access */
OS_EVENT *hdi2ms_session_info_lock = NULL;

#ifdef SHIM_IP_UDP_VOD_PLAYBACK
extern MS_STATUS MS_Init(void) ;
#endif
extern SHIM_CLOCKSYNC_DEVICE     gClockSync[MAX_NUM_CLOCKSYNCS];
#ifdef HDI2MS_LOCK_DEBUG
int lock_debug_count = 0;

#define LOCK_HDI2MS_INFO_DATA_STRUCT() { UBYTE err; MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LOCK_HDI2MS_INFO_DATA_STRUCT counter = %d ",  lock_debug_count++); OSSemPend(hdi2ms_session_info_lock, SESSION_INFO_LOCK_TIMEOUT, &err);\
                                               }

#define UNLOCK_HDI2MS_INFO_DATA_STRUCT() {MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UNLOCK_HDI2MS_INFO_DATA_STRUCT counter = %d \n", lock_debug_count-- );OSSemPost(hdi2ms_session_info_lock);}
#define LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(lock_sem) { UBYTE err;MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT  counter = %d \n",  lock_debug_count++); OSSemPend(lock_sem, SESSION_INFO_LOCK_TIMEOUT, &err);\
                                               }

#define UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(lock_sem) {MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT counter = %d \n",  lock_debug_count-- );OSSemPost(lock_sem);}
#else
#define LOCK_HDI2MS_INFO_DATA_STRUCT() { UBYTE err; OSSemPend(hdi2ms_session_info_lock, SESSION_INFO_LOCK_TIMEOUT, &err);\
                                               }

#define UNLOCK_HDI2MS_INFO_DATA_STRUCT() {OSSemPost(hdi2ms_session_info_lock);}
#define LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(lock_sem) { UBYTE err; OSSemPend(lock_sem, SESSION_INFO_LOCK_TIMEOUT, &err);\
                                               }

#define UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(lock_sem) {OSSemPost(lock_sem);}
#endif

/* MS -> HDI Notification function prototypes */
static void MS2HDINotifyState(XCONNECTION xconnection, MS_STATUS status, MS_ITEM_STATE state);
static void MS2HDINotifyItemEvent(XCONNECTION xconnection, const MS_ITEM_EVENT* pevent) ;
static void MS2HDINotifyXconnInfo(XCONNECTION xconnection, MS_STATUS status, XLONG packet_size);
static void MS2HDINotifyEOF(XCONNECTION xcon, XBOOL is_eof);
static void MS2HDINotifyFramesAdvanced(XCONNECTION xconnection,MS_STATUS status);
static void MS2HDINotifyPrivateData(XCONNECTION xconnection,
                                    XLONG ref_high,
                                    XULONG ref_low,
                                    int size,
                                    const void *data);
static void MS2HDINotifyPosition(XCONNECTION xconnection,
                                 XBOOL is_set,
                                 MS_STATUS status,
                                 XULONG new_position);

static void MS2HDINotifySignedPlayPosition(XCONNECTION xconnection,
                                 XBOOL is_set,
                                 MS_STATUS status,
                                 XLONG new_position);


#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
static void MS2HDINotifyDuration(XCONNECTION      xcon,
                                            XULONG           duration,
                                           MS_STATUS        status);
static void MS2HDINotifyDashSegTime(XCONNECTION xconnection,
                                 MS_DASH_SEGMENT_TIMELINE segment_timeline);
static void MS2HDINotifyDiagnosticInfo(XCONNECTION xconnection,
                                 MS_DIAGNOSTICS_INFO ms_diag_info);
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

static void MS2HDINotifySpeed(XCONNECTION xconnection,
                              XBOOL is_set,
                              MS_STATUS status,
                              XLONG speed);
static void MS2HDINotifyConfigComponent(XCONNECTION xconnection,
                                        MS_COMPONENT_CONFIG_OPERATION operation,
                                        MS_COMPONENT_TYPE component,
                                        MS_STATUS status);
static void MS2HDINotifyControlComponent(XCONNECTION xconnection,
                                         XBOOL is_enabled,
                                         MS_COMPONENT_TYPE component,
                                         MS_STATUS status);

#if (defined SHIM_TRANSCODING_FEATURE) || (defined SHIM_LIVE_TO_NET_STREAMING)
void  MS2HDICB_GetPatPmt(XCONNECTION xconnection,MS_PAT_AND_PMT *pPatPmt);
HDI_STATUS HDI2MS_SetContentPatAndPmt(XCONNECTION xconn,HDI_SHIM_PSI_DATA *psi_data);
HDI_STATUS HDI2MSSendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update);
HDI_STATUS HDI2MSSetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status);
#endif /* SHIM_TRANSCODING_FEATURE */

BOOLEAN SHIM_IsHTTPPlayer( MS_XCON_TYPE  xconn_type  );

BOOLEAN SHIM_IsLocalPlayback(  XCONNECTION xconn );
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
BOOLEAN SHIM_IsUsbCamPlayback(  XCONNECTION xconn );
#endif
extern int SHIM_GetFDByXconnNum ( uint32_t xconn ,BOOLEAN IsDummy );

extern int SHIM_FirstGetXconnByFD ( int  fd,BOOLEAN IsDummy );

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK, IP_FRONTEND_SUPPORTED,SHIM_IP_HTTP_TS_PLAYBACK, SHIM_IP_OTT_PLAYBACK, SHIM_IP_UDP_VOD_PLAYBACK*/

#if defined(SHIM_IP_HTTP_TS_PLAYBACK) ||defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
static void MS2HDINotifyPMTProcessingComplete(
                                XCONNECTION xconnection,
                                MS_STATUS status );
#endif /* SHIM_IP_HTTP_TS_PLAYBACK , SHIM_IP_UDP_VOD_PLAYBACK */

#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
static void MS2HDINotifyPrivateDataEx(
                                XCONNECTION xcon,
                                MS_PRIVATE_DATA *p_private_data );
#endif /* SHIM_IP_OTT_PLAYBACK */

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
static void MS2HDINotifyUserContentComponents(
                                XCONNECTION xcon,
                                MS_STATUS   status,
                                const MS_USER_CONTENT_COMPONENTS        *p_components);

static void MS2HDINotifyNewUCComponentStreams(
                                XCONNECTION xcon,
                                MS_STATUS   status,
                                const MS_USER_CONTENT_COMPONENTS        *p_components);

#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
static void MS2HDINotifyUpdateMulticastAddress(XCONNECTION xcon, MS_STATUS status,
                                     MS_MULTICAST_ACTION requested_action,
                                     MS_MULTICAST_ADDR*    requested_addr_array,
                                     unsigned int  requested_array_size,
                                     unsigned short port);
#endif

#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
extern HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection,
                                  SHIM_PRIVATE_DATA * p_private_data );
#endif /* #if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK)*/


#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
HDI_STATUS SHIM_CopyMSToSHIMUserCompInfo(
                            SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *puserInfoComp,
                            MS_USER_CONTENT_COMPONENT_DESCRIPTION    *pmsInfoComp,
                            int num_comp);
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

UBYTE SHIM_ConvertEncTypeMStoESDType( MS_COMPONENT_ENCODING_TYPE msEncType );

static HDI_STATUS InitHdi2MsSessions(void);
static SHIM_HDI2MS_SESSION_INFO* CreateHdi2MsSession(XCONNECTION xconnection, MS_XCON_TYPE xcon_type);
SHIM_HDI2MS_SESSION_INFO* MapxConnectionToHdi2MsSession(XCONNECTION xconnection);
static void DestroyHdi2MsSession(XCONNECTION xconnection);

extern HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);

extern HDI_STATUS playBackStopVideoDecoderXt (XCONNECTION xcon);

extern HDI_STATUS SHIMGetVideoDecoderState(DEVICE_NO decoder, VIDEO_STATE *videoDecState);
extern HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState);
extern HDI_STATUS playBackStopAudioDecoderXt(XCONNECTION xcon);

extern HDI_STATUS SHIM_SetUserClockSyncJitterValue( int devno, uint32_t ClockJitter);
HDI_STATUS HDI2MSGetXConVideoEncoding(XCONNECTION xconnection, SHIM_HDI2MS_COMPONENT_ENCODING *encoding);
HDI_STATUS HDI2MSSetPids(XCONNECTION xconnection,SHIM_HDI2MS_COMPONENT type,uint32_t pid);
extern HDI_STATUS StartDecoders(XCONNECTION xcon);
extern XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,DEVICE_NO prod_device,XCONNECTION xconnection );
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
HDI_STATUS SHIM_MSHandleErrorEvents( XCONNECTION xconnection,MS_STATUS status, MS_ITEM_STATE state);
#endif /* SHIM_IP_HTTP_TS_PLAYBACK */

HDI_STATUS SHIM_MSConvertMSErrorCodes ( MS_STATUS status,SHIM_MS_STATUS *pShimError );
#if defined(SHIM_IP_HTTP_TS_PLAYBACK) ||defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
HDI_STATUS HDI2MSPMTProcessingComplete(XCONNECTION xconnection);
#endif

#ifdef SHIM_USB_TUNER_SUPPORT
extern XCONNECTION    SHIM_GetOrgXconnByDummyXconn(XCONNECTION xcon);
#endif /* SHIM_USB_TUNER_SUPPORT */

#ifdef SHIM_TRANSCODING_FEATURE
HDI_STATUS   HDI2MSSetPATPMTHandle(XCONNECTION xconnection);
#endif /* SHIM_TRANSCODING_FEATURE */

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
/* Through this function Core will reghister a callback,
    which will be called based on EOF, BOF/Timeout notifcation. */
HDI_STATUS Shim2MS_RegisterIPEventCallback(XCONNECTION xconnection, IP_EVENTNFYCLBK callback)
{
    HDI_STATUS retval = OK;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XCONNECTION %d\n",xconnection);
    do
    {


        retval = COREGetProducerDevInfo(
                        xconnection,
                        &prod_dev_type,
                        &prod_sub_type );

        if (OK != retval )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR," xconnection :%d status:%d",xconnection,retval);
            retval = NOT_OK;
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,LOG_DEBUG_MSG," xconnection :%d status:%d t_prod_dev_type:%d t_prod_sub_type:%d",xconnection,retval,prod_dev_type,prod_sub_type);
        }

        if(prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE)
        {
            DEVICE_NO  device_no;
            PRODUCER_DEV_TYPE    x_prod_type;
            DEVICE_NO            x_prod_dev_no;
            CONSUMER_DEV_TYPE    x_cons_type;
            DEVICE_NO            x_cons_dev_no;
            retval = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
            if(retval != OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", retval);
                retval = NOT_OK;
                break;
            }
            xconnection = SHIM_GetDummyXconnetion(x_prod_type,x_prod_dev_no,xconnection);

        }

        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

         if (hdi2ms_session_information == NULL)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_RegisterIPEventCallback: hdi2ms_session_information  is NULL\n");
            retval = NOT_OK;
            break;
        }

        /* Check whther it is a valid xconnection. */
        /* Check whther it is a valid xconnection. */
        if(FALSE
#ifdef IP_FRONTEND_SUPPORTED
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD))
#endif/*IP_FRONTEND_SUPPORTED*/
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
            ||((prod_sub_type == PRODUCER_DEV_SUB_TYPE_TS) &&  (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER))
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_PLAY_USER_CONTENT))
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS_SECURE) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_PLAY_USER_CONTENT))
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_MSS_VOD) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)) /* check this xconn type */
#endif
#ifdef SHIM_IP_OTT_PLAYBACK
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE))
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR_VOD) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD))
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_UDP_CLIENT))
#endif
#ifdef SHIM_IP_UDP_MULTICAST
            || ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE) && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_UDP_TO_DEMUX))
#endif
        )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_RegisterIPEventCallback: Invalid xconnection\n");
            retval = NOT_OK;
            break;
        }

        /* If the input parameter is NULL then throw an error */
        if(callback == NULL)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_RegisterIPEventCallback: Null function pointer\n");
            retval = NOT_OK;
            break;
        }
        hdi2ms_session_information->ip_event_callback = callback;
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", retval);
    return retval;
}
#endif

#ifdef IP_FRONTEND_SUPPORTED
/* This function sets the parameters required for IP-TV/IP-VOD */
HDI_STATUS Shim2MS_IPSetParams(XCONNECTION xconnection, SHIM_IP_PARAM_TYPE type, SHIM_IP_PARAM *data)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    SHIM_IPFE_DEVICE_CONFIG *ip_config;
    SHIM_IP_NET_SOCKET_LIST *socket_info, *last_socket;
    SHIM_IPFE_NETWORK_CONFIG  *socket_src;
    HDI_STATUS retval = OK;
    uint32_t  protocol_type, ip_dev_mode;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    DEVICE_NO device_no;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XCONNECTION %d\n",xconnection);
    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);
        if( ( hdi2ms_session_information == NULL ) || ( hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD ) )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid xconnection\n");
            retval = NOT_OK;
            break;
        }
        /* check the input parameter if it is wrong then report it. */
        if( ( data == NULL ) || ( type <= SHIM_PARAM_TYPE_INVALID) || (type >= SHIM_PARAM_TYPE_LAST) )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid parameter\n");
            retval = PARAMETER_ERROR;
            break;
        }
        /* Based on the parameter type information perform the device configuration. */
        switch(type)
        {
        case SHIM_PARAM_IPFE_DEVICE_CONFIG: /* Request for IP-Frontend device configuration. */
            ip_config = &data->device_config;
            if( ( ( ip_config->mode <= SHIM_IPFE_MODE_TYPE_INVALID) && ( ip_config->mode >= SHIM_IPFE_MODE_TYPE_LAST) ) ||
                 ( ( ip_config->protocol_type <= SHIM_IPFE_IP_PRO_TYPE_INVALID ) && ( ip_config->protocol_type >= SHIM_IPFE_IP_PRO_TYPE_LAST ) ) )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Unknown Mode or protocol type information\n");
                retval = NOT_OK;
            }
            else
            {
                hdi2ms_session_information->ip_configuration = *ip_config;
            }
            break;
        case SHIM_PARAM_IPFE_NETWORK_CONFIG: /* Request for IP-Frontend Network configuration. */
            socket_src = &data->net_config;
            switch(socket_src->filter_type)
            {
                case SHIM_IP_FILTER_SRC_ONLY:
                if(socket_src->src_ip_address == NULL || socket_src->src_port_num <= 0)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid Source parameter adrdess or port\n");
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: IP-Address = %s Port = %d\n",socket_src->src_ip_address,socket_src->src_port_num);
                    retval = PARAMETER_ERROR;
                }
                break;
                case SHIM_IP_FILTER_DEST_ONLY:
                if(socket_src->dest_ip_address == NULL || socket_src->dest_port_num <= 0)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid destination parameter adrdess or port\n");
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: IP-Address = %s Port = %d\n",socket_src->dest_ip_address,socket_src->dest_port_num);
                    retval = PARAMETER_ERROR;
                }
                break;
                case SHIM_IP_FILTER_SRC_DEST:
                if(socket_src->src_ip_address == NULL || socket_src->dest_ip_address == NULL
                  || socket_src->src_port_num <= 0 || socket_src->dest_ip_address <= 0)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid source or destination parameter adrdess or port");
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: IP-Address = %s Port = %d",socket_src->dest_ip_address,socket_src->dest_port_num);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: IP-Address = %s Port = %d",socket_src->src_ip_address,socket_src->src_port_num);
                    retval = PARAMETER_ERROR;
                }
                break;
                default:/* It should nopt come here in any case */
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Unknown Filter Type\n");
                break;

            }
            break;
#ifdef IP_VOD_SUPPORTED
        case SHIM_PARAM_IP_VOD_SSRC:
        {
            MS_CLIENT_EVENT      p_client_event;
            p_client_event.type = MS_CLIENT_EVENT_SSRC;
            p_client_event.data.ssrc_event.ssrc = data->ssrc;
            MS_ItemInformClientEvent(xconnection,&p_client_event);
            hdi2ms_session_information->ssrc = data->ssrc;
        }
        break;
#endif /*IP_VOD_SUPPORTED */
        case SHIM_PARAM_IP_VOD_IDLE_TIMEOUT:
            hdi2ms_session_information->idle_timeout = data->idle_timeout;
            break;
        default:
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_IPSetParams: Invalid type = %d\n",type);
            break;
        }
        /* if everything is fine and if it is device configuration. */
        if( (retval == OK) && (type == SHIM_PARAM_IPFE_DEVICE_CONFIG)  )
        {
            retval = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
            if(retval != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"***Shim2MS_IPSetParams: COREResolveXconnectionXt returned %u\n", retval);
                return  NOT_OK;
            }
            hdi2ms_session_information->device_info.producer = x_prod_dev_no;
            retval = IPFEOpen(hdi2ms_session_information->device_info.producer);
            if(retval != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEOpen failed!!!");
                retval = NOT_OK;
            }
            else
            {
                switch(hdi2ms_session_information->ip_configuration.protocol_type)
                {
                case SHIM_IPFE_IP_PRO_INET:
                    protocol_type = IP_FRONT_END_PROTOCOL_IPV4;
                    break;

                case SHIM_IPFE_IP_PRO_INET6:
                    protocol_type = IP_FRONT_END_PROTOCOL_IPV6;
                    break;

                default:
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEnd protocol passed is wrong!!!");
                    retval = NOT_OK;
                }
                if(retval == OK)
                {
                    switch(hdi2ms_session_information->ip_configuration.mode)
                    {
                        case SHIM_IPFE_DIRECT_MODE:
                            ip_dev_mode = IP_FRONT_END_MODE_DIRECT;
                            break;
                        case SHIM_IPFE_BUFFERED_MODE:
                            ip_dev_mode = IP_FRONT_END_MODE_BUFFERED;
                            break;
                        default:
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEnd mode passed is wrong!!!");
                            retval = NOT_OK;
                    }
                }
                if( retval == OK)
                {
                    retval = IPFEConfigure(hdi2ms_session_information->device_info.producer, protocol_type, ip_dev_mode);
                    if( retval != OK)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEConfigure failed !!!");
                        retval = NOT_OK;
                    }
                }
            }
        }
        /* if everything is fine and if it is Network configuration. */
        if( (retval == OK) && (type == SHIM_PARAM_IPFE_NETWORK_CONFIG) )
        {
            socket_info = (SHIM_IP_NET_SOCKET_LIST *)malloc(sizeof(SHIM_IP_NET_SOCKET_LIST));
            memcpy(&socket_info->socket, socket_src, sizeof(SHIM_IPFE_NETWORK_CONFIG));
            socket_info->next = NULL;

            /*Add the socket information to the list*/
            if(hdi2ms_session_information->socket_list != NULL)
            {
                /*go to the end of the list*/
                for(last_socket=hdi2ms_session_information->socket_list; last_socket->next != NULL; last_socket = last_socket->next);
                /* add it to the end of the list*/
                last_socket->next = socket_info;
            }
            else
            {
                hdi2ms_session_information->socket_list = socket_info;
            }
        }
    }while(FALSE);
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", retval);
    return retval;
}
#endif /* IP_FRONTEND_SUPPORTED */

#ifdef IP_VOD_SUPPORTED

/*This is the function that will be called when the streaming from the server reaches end*/
HDI_STATUS Shim2MS_NotifyIPStreamingEvent(XCONNECTION xconnection, IP_STREAMING_EVENT_TYPE event)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS retval = OK;
    MS_CLIENT_EVENT      p_client_event;

    HDI_STATUS status = NOT_OK;

    PRODUCER_DEV_TYPE t_prod_dev_type;
    PRODUCER_DEV_SUB_TYPE t_prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;


    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XCONNECTION %d\n",xconnection);
    do
    {
        status = COREGetProducerDevInfo(
                        xconnection,
                        &t_prod_dev_type,
                        &t_prod_sub_type );

        if (OK != status )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR," xconnection :%d status:%d",xconnection,status);
            retval = NOT_OK;
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,LOG_DEBUG_MSG," xconnection :%d status:%d t_prod_dev_type:%d t_prod_sub_type:%d",xconnection,status,t_prod_dev_type,t_prod_sub_type);
        }

        if(t_prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE)
        {
            DEVICE_NO  device_no;
            PRODUCER_DEV_TYPE    x_prod_type;
            DEVICE_NO            x_prod_dev_no;
            CONSUMER_DEV_TYPE    x_cons_type;
            DEVICE_NO            x_cons_dev_no;
            status = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", status);
                retval = NOT_OK;
                break;
            }
            xconnection = SHIM_GetDummyXconnetion(x_prod_type,x_prod_dev_no,xconnection);

        }

        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);
        /* Mapped xconnection should be valid. */
        if(hdi2ms_session_information == NULL || hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_NotifyIPStreamingEvent: Invalid xconnection\n");
            retval = NOT_OK;
            break;
        }
        /* If it is not VOD_END_OF_STREAMING then report it has an error. */
        if( (event <= IP_STREAMING_EVENT_TYPE_INVALID) || (event >= IP_STREAMING_EVENT_TYPE_LAST) )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Shim2MS_NotifyIPStreamingEvent: Unknown event type\n");
            retval = NOT_OK;
            break;
        }
        /* Based on the event type we need to set the */
        p_client_event.type = MS_CLIENT_EVENT_VOD_REACHED_EDGE;
        if(event == IP_STREAMING_EVENT_REACHED_BOS)
        {
            /* Since it is the bignning of the stream. */
            p_client_event.data.vod_reached_edge_event.is_end = 0;
        }
        else if(event == IP_STREAMING_EVENT_REACHED_EOS)
        {
            /* Since it is end of stream. */
            p_client_event.data.vod_reached_edge_event.is_end = 1;
        }
        MS_ItemInformClientEvent(xconnection,&p_client_event);
        hdi2ms_session_information->streaming_ended = TRUE;
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", retval);
    return retval;
}
#endif /*IP_VOD_SUPPORTED */


/* FELIXJ - The do .. while() construct is used in all functions
            to improve readability of code */

HDI_STATUS HDI2MSInit(void)
{
    HDI_STATUS status = NOT_OK;
    int ms_status = OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Initialising... ");

#ifdef USE_XINIT
    if (XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_DRIVERS_READY, NULL) == XSTATUS_OK)
#else        /* For IP UDP VOD playback as in SCTV project Media Streamer component is required and hence SHIM_MS_STUBS shall not be defined in defines.mk */
    if ((ms_status = MS_Init()) == MS_STATUS_OK)
#endif
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_Init() succeeded .. Registering Callback functions!! ");

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        ms_status |= Fusion_Playback_RegisterActivityResponseListener(MS2HDINotifyState);
        ms_status |= Fusion_Playback_RegisterPMTListener((MSNFY_PrivateData)MS2HDINotifyPrivateData);
        ms_status |= Fusion_Playback_RegisterSpeedListener(MS2HDINotifySpeed);
        ms_status |= Fusion_Playback_RegisterPositionListener(MS2HDINotifyPosition);
        ms_status |= Fusion_Playback_RegisterControlComponentListener(MS2HDINotifyControlComponent);
        ms_status |= Fusion_Playback_RegisterConfigComponentListener(MS2HDINotifyConfigComponent);
        ms_status |= Fusion_Playback_RegisterListenerMso(MS2HDINotifyEOF);
#endif
        /*register needed call back functions */
        ms_status = MS_RegisterNfyState(MS2HDINotifyState);
        ms_status |= MS_RegisterNfyItemEvent(MS2HDINotifyItemEvent);
        ms_status |= MS_RegisterNfyXConInfo(MS2HDINotifyXconnInfo);
        ms_status |= MS_RegisterNfyPrivateData((MSNFY_PrivateData)MS2HDINotifyPrivateData);
        ms_status |= MS_RegisterNfyPosition(MS2HDINotifyPosition);
        ms_status |= MS_RegisterNfySpeed(MS2HDINotifySpeed);
        ms_status |= MS_RegisterNfyEOF(MS2HDINotifyEOF);
        ms_status |= MS_RegisterNfyFramesAdvanced(MS2HDINotifyFramesAdvanced);
        ms_status |= MS_RegisterNfyControlComponent(MS2HDINotifyControlComponent);
        ms_status |= MS_RegisterNfyConfigComponent(MS2HDINotifyConfigComponent);
        ms_status |= MS_RegisterNfySignedPosition(MS2HDINotifySignedPlayPosition);

#if (defined SHIM_TRANSCODING_FEATURE) || (defined SHIM_LIVE_TO_NET_STREAMING)
        ms_status |= MS_RegisterGetPatPmtCb(MS2HDICB_GetPatPmt);
#endif /* SHIM_TRANSCODING_FEATURE || SHIM_LIVE_TO_NET_STREAMING */

#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
       ms_status |= MS_RegisterNfyPmtProcessingComplete(MS2HDINotifyPMTProcessingComplete);
#endif /* SHIM_IP_HTTP_TS_PLAYBACK */
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
        ms_status |= MS_RegisterNfyPrivateDataex((MSNFY_PrivateDataEx)MS2HDINotifyPrivateDataEx);
#endif /* SHIM_IP_OTT_PLAYBACK  | SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        ms_status |= MS_RegisterUserContentComponentsNfy(MS2HDINotifyUserContentComponents);
        ms_status |= MS_RegisterNfyDuration(MS2HDINotifyDuration);
        ms_status |= MS_RegisterUserContentDashSegTimelineNfy(MS2HDINotifyDashSegTime);
        ms_status |= MS_RegisterUCNewStreamComponentsNfy(MS2HDINotifyNewUCComponentStreams);
        ms_status |= AbrDiag_RegisterCallback(ABR_DIAG_SOURCE_COMP_MEDIASTREAMER, HDI2MSReadDiagnosticsCallback);
        ms_status |= MS_RegisterDiagnosticInfoNfy(MS2HDINotifyDiagnosticInfo);
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
        ms_status |= MS_RegisterNfyMultcast(MS2HDINotifyUpdateMulticastAddress);
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

        if (ms_status == MS_STATUS_OK)
        {
            if(OK == InitHdi2MsSessions())
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"InitHdi2MsSessions returned OK");
                status = OK;
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"InitHdi2MsSessions returned NOT_OK.. !! ");
            }
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to register callback functions with MS.. !! ");
        }
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_Init() failed .. !! ");
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", status);

    return status;
}

HDI_STATUS HDI2MSOpenItem(XCONNECTION xconnection, SHIM_HDI2MS_OPEN_PARAMS open_params, SHIM_HDI2MS_XCONN_DEVICE_INFO *xconn_devices_info)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    char request_string[MAX_MS_REQUEST_STRING_SIZE] = {0};
    UBYTE sem_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection  :%d,XType  :%d",xconnection,open_params.conn_type);

    do
    {
        if(open_params.conn_type >= MS_XCON_TYPE_LAST)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid xConn Type");
            break;
        }

        hdi2ms_session_information = CreateHdi2MsSession(xconnection, open_params.conn_type);
        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Max number of HDI2MS sessions exceeded");
            break;
        }

        if (xconn_devices_info != NULL)
        {
            /* Copy the device information */
            memcpy((void *)&(hdi2ms_session_information->device_info), (void *)xconn_devices_info, sizeof(SHIM_HDI2MS_XCONN_DEVICE_INFO));
        }

        if (SHIM_IsHTTPPlayer(open_params.conn_type))
        {
            if ( (NULL == open_params.open_params.http_params.pUrl_path)
            || (NULL == open_params.open_params.http_params.pParams) )
            {
                status = NOT_OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Http URL (%x) or Parameters(%x) is NULL\n",open_params.open_params.http_params.pUrl_path,open_params.open_params.http_params.pParams);
                MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                break;
            }
            else
            {
                if ((strlen(open_params.open_params.http_params.pUrl_path) + strlen(open_params.open_params.http_params.pParams) >= (MAX_MS_REQUEST_STRING_SIZE - MAX_MS_URL_PREFIX_STRING_SIZE)))
                {
                    status = NOT_OK;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Length of the Http URL + Parameters exceed the limit of %d \r\n",MAX_MS_REQUEST_STRING_SIZE);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                    break;
                }
            }
        }
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
        else if(open_params.conn_type == MS_XCON_TYPE_UDP_CLIENT)
        {
            if ( (NULL == open_params.open_params.udp_params.pUrl_path)
#ifdef REVISIT /* Discussed with CORE and params will be NULL  since bit rate is not present. Params kept as reserved so that if later params are sent we dont have to add */
            || (NULL == open_params.open_params.udp_params.pParams)
#endif
            )
            {
                status = NOT_OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Http URL (%x) or Parameters(%x) is NULL\n",open_params.open_params.udp_params.pUrl_path,open_params.open_params.udp_params.pParams);
                MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                break;
            }
            else
            {
                /*if ((strlen(open_params.open_params.udp_params.pUrl_path) + strlen(open_params.open_params.udp_params.pParams) >= (MAX_MS_REQUEST_STRING_SIZE - MAX_MS_URL_PREFIX_STRING_SIZE)))*/
                /* Discussed with CORE and params will be NULL  since bit rate is not present. Params kept as reserved so that if later params are sent we dont have to add */
                if ((strlen(open_params.open_params.udp_params.pUrl_path)) >= (MAX_MS_REQUEST_STRING_SIZE - MAX_MS_URL_PREFIX_STRING_SIZE))

                {
                    status = NOT_OK;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"Length of the udp URL + Parameters exceed the limit of %d \r\n",MAX_MS_REQUEST_STRING_SIZE);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                    break;
                }
            }
        }
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
        else if(open_params.conn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
        {
            if ( (NULL == open_params.open_params.udp_params.pUrl_path)
#ifdef REVISIT /* Discussed with CORE and params will be NULL  since bit rate is not present. Params kept as reserved so that if later params are sent we dont have to add */
            || (NULL == open_params.open_params.udp_params.pParams)
#endif
            )
            {
                status = NOT_OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Http URL (%x) or Parameters(%x) is NULL\n",open_params.open_params.udp_params.pUrl_path,open_params.open_params.udp_params.pParams);
                MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                break;
            }
            else
            {
                /*if ((strlen(open_params.open_params.udp_params.pUrl_path) + strlen(open_params.open_params.udp_params.pParams) >= (MAX_MS_REQUEST_STRING_SIZE - MAX_MS_URL_PREFIX_STRING_SIZE)))*/
                /* Discussed with CORE and params will be NULL  since bit rate is not present. Params kept as reserved so that if later params are sent we dont have to add */
                if ((strlen(open_params.open_params.udp_params.pUrl_path)) >= (MAX_MS_REQUEST_STRING_SIZE - MAX_MS_URL_PREFIX_STRING_SIZE))

                {
                    status = NOT_OK;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"Length of the udp URL + Parameters exceed the limit of %d \r\n",MAX_MS_REQUEST_STRING_SIZE);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
                    break;
                }
            }
        }
#endif /* SHIM_IP_UDP_MULTICAST */

        switch(open_params.conn_type)
        {
            case MS_XCON_TYPE_LOCAL_PLAYBACK:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_LOCAL_PLAYBACK");

                if(SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM == open_params.open_params.pb_params.content_encryption_type)
                {
                    sprintf(request_string, "src_file=\"%s\" is_drm_protected=\"true\" ",open_params.open_params.pb_params.disk_path);
                }
                else
                {
                    sprintf(request_string, "src_file=\"%s\" is_drm_protected=\"false\" ",open_params.open_params.pb_params.disk_path);
                }

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                hdi2ms_session_information->bIsFusionRecording = (open_params.open_params.pb_params.fusion_vfile_locator!=NULL)?TRUE:FALSE;
#endif
            break;
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
            case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER");
                sprintf(request_string,"src_url=\"%s\" %s ", open_params.open_params.http_params.pUrl_path,open_params.open_params.http_params.pParams);
            break;
#endif
#ifdef SHIM_IP_OTT_PLAYBACK
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE");
                sprintf(request_string,"download_src_url=\"%s\" %s ", open_params.open_params.http_params.pUrl_path,open_params.open_params.http_params.pParams);
            break;
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD");
                sprintf(request_string,"download_src_url=\"%s\" %s ", open_params.open_params.http_params.pUrl_path,open_params.open_params.http_params.pParams);
            break;
#endif

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
           case MS_XCON_TYPE_PLAY_USER_CONTENT:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAY_USER_CONTENT");
                if(FALSE == open_params.open_params.http_params.is_secure)
                {
                    sprintf(
                        request_string,
                        "user_content_source=\"%s\" %s is_secure=\"false\" content_type=%d",
                        open_params.open_params.http_params.pUrl_path,
                        open_params.open_params.http_params.pParams,
                        open_params.open_params.http_params.content_type);
                }
                else
                {
                    sprintf(
                        request_string,
                        "user_content_source=\"%s\" %s is_secure=\"true\" content_type=%d ",
                        open_params.open_params.http_params.pUrl_path,
                        open_params.open_params.http_params.pParams,
                        open_params.open_params.http_params.content_type);
                }
                break;
           case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD");
                sprintf(request_string,"download_src_url=\"%s\" %s",open_params.open_params.http_params.pUrl_path,open_params.open_params.http_params.pParams);
                break;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
            case MS_XCON_TYPE_LOCAL_RECORD:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_LOCAL_RECORD");
                if(FILE_LINEAR_NEW == open_params.open_params.rec_params.open_mode)
                {
                    sprintf(request_string, "dest_file=\"%s\" append_to_file=\"false\" open_new_file=\"true\"  is_drm_protected=", open_params.open_params.rec_params.disk_path);
                }
                else if(FILE_LINEAR_APPEND == open_params.open_params.rec_params.open_mode)
                {
                    sprintf(request_string, "dest_file=\"%s\" append_to_file=\"true\"  open_new_file=\"false\"  is_drm_protected=", open_params.open_params.rec_params.disk_path);
                }
                if(SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM == open_params.open_params.rec_params.content_encryption_type)
                {
                    strcat(request_string, " \"true\"");
                }
                else
                {
                    strcat(request_string, " \"false\"");
                }
            break;
#ifdef ENABLE_BDL_SUPPORT

            case MS_XCON_TYPE_LOCAL_BDL_RECORD:
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_LOCAL_BDL_RECORD");
                sprintf(request_string, "append_to_file=\"false\" open_new_file=\"false\"");
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS Request String is empty and it is :%s\n",request_string);
            break;
#endif
#ifdef METRO_IP_TUNING
            case MS_XCON_TYPE_CLIENT_LIVE:
            {
                int i=0;
                int index = 0;
                SHIM_HDI2MS_IP_NET_SRC* list;

                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_CLIENT_LIVE");

                list = open_params.open_params.client_live_params.client_live_net_sources.list;

                for (; (i < open_params.open_params.client_live_params.client_live_net_sources.no_of_items) && (index < MAX_MS_REQUEST_STRING_SIZE); i++)
                {

                    if (list[i].type == SHIM_HDI2MS_NET_SRC_TYPE_DATA)
                    {
                        index += sprintf(&(request_string[index]), "data_net_src=\"%s:%d\" ",list[i].ip_address, list[i].port_num);
                    }
                    else if (list[i].type == SHIM_HDI2MS_NET_SRC_TYPE_AV)
                    {
                        index += sprintf(&(request_string[index]), "av_net_src=\"%s:%d\" ",list[i].ip_address, list[i].port_num);
                    }
                }
                break;
            }
#endif
#ifdef IP_VOD_SUPPORTED
            case MS_XCON_TYPE_CLIENT_VOD:
                break;
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            case MS_XCON_TYPE_UDP_CLIENT:
                sprintf(request_string,"%s", open_params.open_params.udp_params.pUrl_path);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_UDP_CLIENT : request_string -> %s",request_string);
                break;
#endif /* SHIM_IP_UDP_VOD_PLAYBACK*/
#ifdef SHIM_IP_UDP_MULTICAST
            case MS_XCON_TYPE_UDP_TO_DEMUX:
                sprintf(request_string,"%s", open_params.open_params.udp_params.pUrl_path);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_UDP_TO_DEMUX : request_string -> %s",request_string);
                break;
#endif /* SHIM_IP_UDP_MULTICAST*/
#ifdef SHIM_USB_TUNER_SUPPORT
            case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
            {
                strcpy(request_string,"");
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX : request_string -> %s",request_string);
            }
                break;
#endif /* SHIM_USB_TUNER_SUPPORT */
#ifdef SHIM_TRANSCODING_FEATURE
           case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
           {
			if(SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM == open_params.open_params.drm2net_params.content_encryption_type)
			{
				sprintf(request_string,
					 "content_url=\"%s\" client_address=\"%s\" is_drm_protected=\"true\" src_file=\"%s\" transcode_source= \"%s\"",
					 open_params.open_params.drm2net_params.content_url,
					 open_params.open_params.drm2net_params.client_address,
					 open_params.open_params.drm2net_params.file_name,
					 (open_params.open_params.drm2net_params.is_rb == TRUE) ? "rb": "record");
			}
			else
			{
			   sprintf(request_string,
					 "content_url=\"%s\" client_address=\"%s\" is_drm_protected=\"false\" src_file=\"%s\" transcode_source= \"%s\"",
					 open_params.open_params.drm2net_params.content_url,
					 open_params.open_params.drm2net_params.client_address,
					 open_params.open_params.drm2net_params.file_name,
					 (open_params.open_params.drm2net_params.is_rb == TRUE) ? "rb": "record");
			}

			  MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET : request_string -> %s",request_string);
           }
               break;
#ifdef SHIM_SYNC_AND_GO_FEATURE
           case MS_XCON_TYPE_TRANSCODE_TO_DISK:
           {
                char buff[HDI_SHIM_MAX_PARAMS_LENGTH];
                FILE_OPEN_MODE open_mode;

                if ( OK == COREGetDestinationFilename(xconnection,HDI_SHIM_MAX_PARAMS_LENGTH,buff,&open_mode) )
                {
                   if(FILE_LINEAR_NEW == open_mode)
                   {
                       sprintf(request_string,
				"src_file=\"%s\" dest_file=\"%s\" append_to_file=\"false\" open_new_file=\"true\" transcode_source= record ",
				open_params.open_params.drm2file_params.file_name,buff); /* transcode_source is always remains record, if we need changes in future we will add it later */
                   }
                   else if(FILE_LINEAR_APPEND == open_mode)
                   {
                       sprintf(request_string,
			   	"src_file=\"%s\" dest_file=\"%s\" append_to_file=\"true\"  open_new_file=\"false\" transcode_source= record ",
			   	open_params.open_params.drm2file_params.file_name,buff); /* transcode_source is always remains record, if we need changes in future we will add it later */
                   }

			/* vedha - strcat() requires additional space at the end of the above sprintf statements!! */
                   if(SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM == open_params.open_params.drm2file_params.content_encryption_type)
                   {
                       strcat(request_string, "is_drm_protected=\"true\"");
                   }
                   else
                   {
                       strcat(request_string, "is_drm_protected=\"false\"");
                   }
                }
                else
                {
                     MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREGetDestinationFilename failed !!!");
                }
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_TRANSCODE_TO_DISK : request_string -> %s open_mode: %d ",request_string,open_mode);

           }
             break;
          case MS_XCON_TYPE_TRANSFER_TO_NET:
          {
                sprintf(request_string, "content_url=\"%s\" client_address=\"%s\" src_file=\"%s\"", open_params.open_params.cont_trans_params.content_url,open_params.open_params.cont_trans_params.client_address,open_params.open_params.cont_trans_params.file_name);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_TRANSFER_TO_NET : request_string -> %s",request_string);
          }
            break;
#endif /* SHIM_SYNC_AND_GO_FEATURE */
#endif /* SHIM_TRANSCODING_FEATURE */

#ifdef SHIM_LIVE_TO_NET_STREAMING
          case MS_XCON_TYPE_LIVE_TO_NET:
          {
                sprintf(request_string, "cm_connection=\"%u\" http_callback_identifier=\"%u\" dest_udn=\"%s\"",
					open_params.open_params.live_to_net_params.connection_manager_id,
					open_params.open_params.live_to_net_params.http_request_id,
					open_params.open_params.live_to_net_params.unique_device_name);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_LIVE_TO_NET : request_string -> %s",request_string);
          }
            break;

            case MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
            {
                sprintf(request_string, "content_url=\"%s\" client_address=\"%s\"",
                        open_params.open_params.live2_horizontal_client_params.content_url,
                        open_params.open_params.live2_horizontal_client_params.client_address);

                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT : request_string -> %s",request_string);
            }
            break;

#endif
            case MS_XCON_TYPE_PLAYBACK_TO_CD:
            {
                sprintf(request_string, "content_url=\"%s\" is_drm_protected=\"true\" client_address=\"%s\" src_file=\"%s\"",
                        open_params.open_params.drm2net_params.content_url,
                        open_params.open_params.drm2net_params.client_address,
                        open_params.open_params.drm2net_params.file_name);

                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAYBACK_TO_CD : request_string -> %s",request_string);
            }
            break;

          case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
          {
                sprintf(request_string, "src_file= \"%s\" start_pos = \"0\" is_drm_protected=\"true\" cm_connection=\"%u\" http_callback_identifier=\"%u\" dest_udn=\"%s\"",
                open_params.open_params.drm2netv_params.file_name,open_params.open_params.live_to_net_params.connection_manager_id,
                open_params.open_params.drm2netv_params.http_request_id,
                open_params.open_params.drm2netv_params.unique_device_name);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAYBACK_TO_NETWORK : request_string -> %s",request_string);
           }
           break;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
          case MS_XCON_TYPE_USB_CAM_LIVE:
           {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_USB_CAM_LIVE ");
           }
           break;
#endif

#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
          case MS_XCON_TYPE_STREAM_FROM_NETWORK:
          {
                sprintf(request_string, "cm_connection=\"%u\" http_callback_identifier=\"%u\" gw_service_locator=\"%s\"",
					open_params.open_params.stream_from_net_params.connection_manager_id,
					open_params.open_params.stream_from_net_params.http_request_id,
					open_params.open_params.stream_from_net_params.gw_service_locator);
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_STREAM_FROM_NETWORK : request_string -> %s",request_string);
          }
            break;
#endif
            default:
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid XCon Type for request preparation !!!");
                break;
        }

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS Request String = %s\n", request_string);
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_Open(xconnection, open_params.open_params.pb_params.fusion_vfile_locator, request_string);
        }
        else
#endif
        {
            MS_OpenItem(xconnection, open_params.conn_type, request_string);
        }
        OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        if(sem_err != OS_NO_ERR)
        {
            /* Is it needed ? anyway we free up the session due to error */
            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }
        else
        {
            if(MS_ITEM_OPENED == hdi2ms_session_information->ms_item_state)
            {
                status = OK;
                hdi2ms_session_information->prev_ms_item_state = MS_ITEM_OPENED;
                hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_OPEN; /*set the flag to open */
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_OPENED but received %d !!!", hdi2ms_session_information->ms_item_state);
                break;
            }
        }

    }while(FALSE);

    if ((NULL != hdi2ms_session_information) && (OK != status))
    {
        DestroyHdi2MsSession(xconnection);
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Destroyed the HDI2MSSession");
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}

HDI_STATUS HDI2MSPrepareItem(XCONNECTION xconnection, SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = OK;
    UBYTE request_string[MAX_MS_REQUEST_STRING_SIZE] = {0};
    UBYTE sem_err;
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XConnection = %d",xconnection);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    do
    {
        if (hdi2ms_session_information == NULL)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"hdi2ms_session_information is NULL , xcon : %lx !!!",xconnection);
            status = NOT_OK;
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Copy the device information */
        memcpy((void *)&(hdi2ms_session_information->device_info), (void *)&xconn_devices_info, sizeof(SHIM_HDI2MS_XCONN_DEVICE_INFO));
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) ||defined(SHIM_TRANSCODING_FEATURE) ||defined (SHIM_LIVE_TO_NET_STREAMING) || defined(SHIM_PLAY_FROM_NETWORK_STREAMING) || defined(SHIM_PVR_WITH_DRM)
        if ( 0
#ifdef SHIM_IP_OTT_PLAYBACK
             || (MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
             || (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
#endif
            )
        {
            if ( (1 == xconn_devices_info.prepareItemCount ) && (hdi2ms_session_information->ms_item_state == MS_ITEM_OPENED)  )
            {
                sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\" level=\"1\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
            }
            else if ( (2 == xconn_devices_info.prepareItemCount) && (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED)  )
            {
                if(hdi2ms_session_information->drm_license_identifier == NULL)
                {
                    sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\" level=\"2\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                }
                else
                {
                    sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\" level=\"2\" drm_license_identifier=\"%s\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE,hdi2ms_session_information->drm_license_identifier);
                }
            }
            else
            {
                status = NOT_OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid level type passed");
            }
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }
        else if ((MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == hdi2ms_session_information->xconn_type)
#ifdef SHIM_SYNC_AND_GO_FEATURE
          || (MS_XCON_TYPE_TRANSCODE_TO_DISK == hdi2ms_session_information->xconn_type)
          || (MS_XCON_TYPE_TRANSFER_TO_NET == hdi2ms_session_information->xconn_type)
#endif /* SHIM_SYNC_AND_GO_FEATURE */

#ifdef SHIM_LIVE_TO_NET_STREAMING
          || (MS_XCON_TYPE_LIVE_TO_NET  == hdi2ms_session_information ->xconn_type )
          || (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT  == hdi2ms_session_information ->xconn_type )
#endif /* SHIM_LIVE_TO_NET_STREAMING */
          || (MS_XCON_TYPE_PLAYBACK_TO_NETWORK  == hdi2ms_session_information ->xconn_type )
          || (MS_XCON_TYPE_PLAYBACK_TO_CD  == hdi2ms_session_information ->xconn_type )
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
          || (MS_XCON_TYPE_STREAM_FROM_NETWORK == hdi2ms_session_information ->xconn_type )
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
            )
         {
            if ( (1 == xconn_devices_info.prepareItemCount ) && (hdi2ms_session_information->ms_item_state == MS_ITEM_OPENED)  )
            {
                if (MS_XCON_TYPE_PLAYBACK_TO_NETWORK  == hdi2ms_session_information ->xconn_type )
                {
                    sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\" level=\"1\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                }
                else
                {
                    sprintf((char*)request_string,"%s=\"%d\"  level=\"1\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                }
            }
            else if ( (2 == xconn_devices_info.prepareItemCount) && (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED)  )
            {
                if(hdi2ms_session_information->drm_license_identifier != NULL)
                {
                    sprintf((char*)request_string,"level=\"2\" drm_license_identifier=\"%s\"",hdi2ms_session_information->drm_license_identifier);
                }
		else
                {
                    sprintf((char*)request_string,"level=\"2\"");
                }
            }
            else if ( (3 == xconn_devices_info.prepareItemCount) && (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED_LEVEL_2)  )
            {
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			/* this should be after prepare item 2 */
			if (MS_XCON_TYPE_STREAM_FROM_NETWORK == hdi2ms_session_information ->xconn_type )
			{
				sprintf((char*)request_string,"level=\"3\"");
			}
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
            }
            else
            {
                status = NOT_OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid level type passed prepareItemCount[%d] ms_item_state[%d]",
					xconn_devices_info.prepareItemCount,
					hdi2ms_session_information->ms_item_state);
            }
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
         }
	  else if(MS_XCON_TYPE_LOCAL_RECORD == hdi2ms_session_information->xconn_type)
	  {
#ifdef SHIM_PVR_WITH_DRM
            if ( (1 == xconn_devices_info.prepareItemCount ) && (hdi2ms_session_information->ms_item_state == MS_ITEM_OPENED)  )
            {
                sprintf((char*)request_string,"%s=\"%d\"  level=\"1\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
            }
            else if ( (2 == xconn_devices_info.prepareItemCount) && (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED)  )
            {
                if(hdi2ms_session_information->drm_license_identifier != NULL)
                {
                    sprintf((char*)request_string,"level=\"2\" drm_license_identifier=\"%s\"",hdi2ms_session_information->drm_license_identifier);
                }
		  else
                {
                    sprintf((char*)request_string,"level=\"2\"");
                }
            }
#else
            sprintf((char*)request_string,"%s=\"%d\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);/* in case of MPEG2 */
#endif
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
         }
        else if(MS_XCON_TYPE_LOCAL_PLAYBACK == hdi2ms_session_information->xconn_type)
        {
#ifdef SHIM_PVR_WITH_DRM
              if ( (1 == xconn_devices_info.prepareItemCount ) && (hdi2ms_session_information->ms_item_state == MS_ITEM_OPENED)  )
              {
                  sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
              }
              else if ( (2 == xconn_devices_info.prepareItemCount) && (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED)  )
              {
                  if(hdi2ms_session_information->drm_license_identifier != NULL)
                  {
                      sprintf((char*)request_string,"level=\"2\" drm_license_identifier=\"%s\"",hdi2ms_session_information->drm_license_identifier);
                  }
            else
                  {
                      sprintf((char*)request_string,"level=\"2\"");
                  }
              }
#else
              sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
#endif
              UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
           }
        else
#endif /* SHIM_IP_OTT_PLAYBACK */
        {
            if ((hdi2ms_session_information->ms_item_state == MS_ITEM_OPENED)
#ifdef ENABLE_BDL_SUPPORT
            || ((MS_XCON_TYPE_LOCAL_BDL_RECORD == hdi2ms_session_information->xconn_type) &&
            (hdi2ms_session_information->ms_item_state == MS_ITEM_FREED))
#endif
            )
            {
#ifdef IP_VOD_SUPPORTED
                HDI_STATUS rv;
                uint32_t  protocol_type, ip_dev_mode;
#endif
                switch(hdi2ms_session_information->xconn_type)
                {
                    case MS_XCON_TYPE_LOCAL_PLAYBACK:
                        sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                        break;
#ifdef SHIM_USB_TUNER_SUPPORT
            case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
                        sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
             break;
#endif/*SHIM_USB_TUNER_SUPPORT*/

#ifdef SHIM_IP_HTTP_TS_PLAYBACK
                    case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
                        sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                        break;
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                    case MS_XCON_TYPE_PLAY_USER_CONTENT:
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAY_USER_CONTENT");
                        sprintf((char*)request_string,"from_where = \"begin\" speed =\"1000\" start_pos = \"0\"");
                        break;

                    case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD");
			   if(hdi2ms_session_information->drm_license_identifier != NULL)
			   {
                        	sprintf((char*)request_string,"from_where = \"begin\" speed =\"1000\" start_pos = \"0\" drm_license_identifier=\"%s\"",hdi2ms_session_information->drm_license_identifier);
			   }
			   else
			   {
                        	sprintf((char*)request_string,"from_where = \"begin\" speed =\"1000\" start_pos = \"0\"");
			   }
                        break;

#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                    case MS_XCON_TYPE_LOCAL_RECORD:
                        sprintf((char*)request_string,"%s=\"%d\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);/* in case of MPEG2 */
                        break;
#ifdef METRO_IP_TUNING
                    case MS_XCON_TYPE_CLIENT_LIVE:
                        sprintf((char*)request_string,"%s=\"%d\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);/* in case of MPEG2 */
                        break;
#endif
#ifdef ENABLE_BDL_SUPPORT
                    case MS_XCON_TYPE_LOCAL_BDL_RECORD:
                        sprintf((char*)request_string,"%s=\"%d\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);/* in case of MPEG2 */
                        break;
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                    case MS_XCON_TYPE_UDP_CLIENT:
                        sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                        break;
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                    case MS_XCON_TYPE_UDP_TO_DEMUX:

                        if( hdi2ms_session_information->device_info.cons_dev_type == CDT_DECODER)
                        {

                            sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\" clock_sync_jitter=\"%d\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE, (((ClockSyncCapsV1 *)gClockSync[0].ClockSyncCaps.capability)->jitterToleranceMax)/2);

                        }
                        else
                        {
                            sprintf((char*)request_string,"%s=\"%d\" from_where = \"begin\" speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);
                        }
                        break;
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */

#ifdef IP_VOD_SUPPORTED
                    case MS_XCON_TYPE_CLIENT_VOD:
                        sprintf((char*)request_string,"%s=\"%d\"speed =\"1000\" start_pos = \"0\"","packet_size", MPEG2_TRANSPORT_PACKET_SIZE);/* in case of MPEG2 */
                        rv = IPFEOpen(hdi2ms_session_information->device_info.producer);
                        if(rv != OK)
                        {
                           MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEOpen failed!!!");
                           status = NOT_OK;
                        }
                        else
                        {
                            switch(hdi2ms_session_information->ip_configuration.protocol_type)
                            {
                                case SHIM_IPFE_IP_PRO_INET:
                                    protocol_type = IP_FRONT_END_PROTOCOL_IPV4;
                                    break;

                                case SHIM_IPFE_IP_PRO_INET6:
                                    protocol_type = IP_FRONT_END_PROTOCOL_IPV6;
                                    break;

                                default:
                                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEnd protocol passed is wrong!!!");
                                    status = NOT_OK;
                            }
                            if(status == OK)
                            {
                                switch(hdi2ms_session_information->ip_configuration.mode)
                                {
                                    case SHIM_IPFE_DIRECT_MODE:
                                        ip_dev_mode = IP_FRONT_END_MODE_DIRECT;
                                        break;
                                    case SHIM_IPFE_BUFFERED_MODE:
                                        ip_dev_mode = IP_FRONT_END_MODE_BUFFERED;
                                        break;
                                    default:
                                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFrontEnd mode passed is wrong!!!");
                                        status = NOT_OK;
                                }
                            }
                            if( status == OK)
                            {
                                rv = IPFEConfigure(hdi2ms_session_information->device_info.producer, protocol_type, ip_dev_mode);
                                if( rv != OK)
                                {
                                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEConfigure failed !!!");
                                    status = NOT_OK;
                                }
                                else
                                {
                                    SHIM_IP_NET_SOCKET_LIST *sock_list;
                                    short ip_dev_filter_mask;
                                    char *src_ip, *dest_ip;

                                    for(sock_list = hdi2ms_session_information->socket_list; sock_list != NULL; sock_list = sock_list->next)
                                    {
                                        switch(sock_list->socket.filter_type)
                                        {
                                            case SHIM_IP_FILTER_SRC_ONLY:
                                                ip_dev_filter_mask = IP_FRONT_END_FILTERMASK_SRC;
                                                src_ip = sock_list->socket.src_ip_address;
                                                dest_ip = NULL;
                                                sock_list->socket.dest_port_num = 0;
                                                break;

                                            case SHIM_IP_FILTER_DEST_ONLY:
                                                ip_dev_filter_mask = IP_FRONT_END_FILTERMASK_DST;
                                                dest_ip = sock_list->socket.dest_ip_address;
                                                src_ip = NULL;
                                                sock_list->socket.src_port_num = 0;
                                                break;

                                            case SHIM_IP_FILTER_SRC_DEST:
                                                ip_dev_filter_mask = IP_FRONT_END_FILTERMASK_SRC_DST;
                                                src_ip = sock_list->socket.src_ip_address;
                                                dest_ip = sock_list->socket.dest_ip_address;
                                                break;
                                        }

                                        rv = IPFEAddGroup(hdi2ms_session_information->device_info.producer, src_ip, sock_list->socket.src_port_num,
                                                               dest_ip, sock_list->socket.dest_port_num, ip_dev_filter_mask);
                                        if( rv != OK)
                                        {
                                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEAddGroup failed!!!");
                                            status = NOT_OK;
                                        }
                                    }
                                }
                            }
                        }
                        break;
#endif
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                    case MS_XCON_TYPE_USB_CAM_LIVE:
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_USB_CAM_LIVE ");
                    }
                    break;
#endif
                   default:
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSPrepareItem: Invalid xconnection type = %d\n",hdi2ms_session_information->xconn_type);
                        status = NOT_OK;
                        break;

                }
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                if(status != OK)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSPrepareItem: Error In the configuration\n");
                    break;
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"State != MS_ITEM_OPENED.. So, not calling MS_PREPARE !! Current State = %d", hdi2ms_session_information->ms_item_state);
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                status = NOT_OK;
            }
        }
        if (OK == status)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Request String = %s ", request_string);

            /* Copy the device information */

            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"XConn Device Info : XConn = %d Prod = %d Cons = %d Demux = %d CT = %d PT = %d",
                                                xconnection,
                                                hdi2ms_session_information->device_info.producer,
                                                hdi2ms_session_information->device_info.consumer,
                                                hdi2ms_session_information->device_info.demux,
                                                hdi2ms_session_information->device_info.cons_dev_type,
                                                hdi2ms_session_information->device_info.prod_dev_type);

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
           if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
           {
                Fusion_Playback_Prepare(xconnection,(const char *)request_string);
           }
           else
#endif
           {
                MS_PrepareItem(xconnection,(const char *) request_string);
           }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            if ( MS_XCON_TYPE_PLAY_USER_CONTENT != hdi2ms_session_information ->xconn_type
			&& MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD != hdi2ms_session_information ->xconn_type)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
            {
                OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);


                if(sem_err != OS_NO_ERR)
                {
                    LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                    /* We use this for indicating timeout from MS - Is this a
                    good practise? */
                    hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                    hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                }
                else
                {
                     if((MS_ITEM_PREPARED == hdi2ms_session_information->ms_item_state)
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) ||defined(SHIM_TRANSCODING_FEATURE) ||defined(SHIM_LIVE_TO_NET_STREAMING) ||defined (SHIM_PLAY_FROM_NETWORK_STREAMING) || defined(SHIM_PVR_WITH_DRM)
                        || (MS_ITEM_PREPARED_LEVEL_2 == hdi2ms_session_information->ms_item_state)
#endif /* SHIM_IP_OTT_PLAYBACK  | SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			|| (MS_ITEM_PREPARED_LEVEL_3 == hdi2ms_session_information->ms_item_state)
#endif
                                    )
                    {
                        hdi2ms_session_information->prev_ms_item_state = hdi2ms_session_information->ms_item_state;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
                    }
                    else
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_PREPARED but received %d !!!", hdi2ms_session_information->ms_item_state);
                        status = NOT_OK;


                        if ( hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
                        {
                            int ret = OK;


                            switch ( hdi2ms_session_information ->ms_status )
                            {
                                case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
                                {
                                    status = HDISHIM_ERR_SERVER_ACCESS_FORBIDDEN;
                                }
                                break;
                                case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
                                {
                                    status = HDISHIM_ERR_SERVER_BUSY;
                                }
                                break;
                                case MS_STATUS_FILE_READ_ERROR:
                                {
                                    status = HDISHIM_ERR_READ_ERROR;
                                }
                                break;
                                case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
                                {
                                    status = HDISHIM_ERR_SERVER_CONNECTION_ERROR;
                                }
                                break;
                                case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
                                {
                                    status = HDISHIM_ERR_CLIENT_CONNECTION_LOST;
                                }
                                break;
                                case MS_STATUS_NETWORK_TIMED_OUT:
                                {
                                    status = HDISHIM_ERR_NETWORK_READ_TIME_OUT;
                                }
                                break;
                                case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR :
                                {
                                   status = HDISHIM_ERR_CLIENT_CONNECTION_FAILED;
                                }
                                break;

                                default:
                                {
                                    ret = NOT_OK;
                                }
                            }

                            if ( OK != ret )
                            {
                                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Item error reported ms_status:%d",status);
                            }

                        }
                    }
                }
            }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_XCON_TYPE_PLAY_USER_CONTENT / MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD type so  api returning without blocking");
            }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

        }
    }while(FALSE);
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}

HDI_STATUS HDI2MSRunItem(XCONNECTION xconnection)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }
        else if(hdi2ms_session_information->ms_item_state == MS_ITEM_RUNNING)/* If it is already running then return success. */
        {
            status = OK;
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ITEM Is in Running State .. Xconn = %d", xconnection);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef IP_VOD_SUPPORTED
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
        {
/*          Since MS is going to perform controling of IP Front-End device SHIM will not start this device.
            This is just a dummy call to start the Ip-Front end device to maintain the state. */
            status = IPFEStart(hdi2ms_session_information->device_info.producer);
            if(status != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEStart failed !!!");
                status = NOT_OK;
            }
        }
#endif

#ifdef SHIM_LIVE_TO_NET_STREAMING
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)
        {
            /* We are setting flag as RUN called, so that SHIM will call MS_Stop,
             * without checking whether MS Response for MS_RunItem came or not
             */
            hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_RUN_CALLED;
        }
#endif /* SHIM_LIVE_TO_NET_STREAMING */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_Run(xconnection);
        }
        else
#endif
        {
            MS_RunItem(xconnection);
        }
#ifdef SHIM_LIVE_TO_NET_STREAMING
        /* For Live to Net case we are not waiting in Semaphore as MS is notifying SHIM
         * as RUNNING or ERROR after some time, so till that time we can't block CORE.
         * RUNNING - HTTP Request came from IPC within the timeout period.
         * ERROR - HTTP request did not come from IPC within the timeout period..
         */
        if(hdi2ms_session_information->xconn_type != MS_XCON_TYPE_LIVE_TO_NET)
#endif /* SHIM_LIVE_TO_NET_STREAMING */
        {
            OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            if(sem_err != OS_NO_ERR)
            {
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
            else
            {
                if(MS_ITEM_RUNNING == hdi2ms_session_information->ms_item_state)
                {
                    hdi2ms_session_information->prev_ms_item_state = MS_ITEM_RUNNING;
                    status = OK;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_RUNNING but received %d !!!", hdi2ms_session_information->ms_item_state);
                    break;
                }
            }
        }
#ifdef SHIM_LIVE_TO_NET_STREAMING
        else
        {
            status = OK;
            MS_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Not Waiting on Semaphore, JUST Return OK, Xconnection = %d", xconnection);
        }
#endif /* SHIM_LIVE_TO_NET_STREAMING */
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}

#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
HDI_STATUS HDI2MSPMTProcessingComplete(XCONNECTION xconnection)
{
    HDI_STATUS hdi_status = NOT_OK;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    UBYTE sem_err;
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d ",xconnection);


    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }
        if(hdi2ms_session_information->ms_item_state == MS_ITEM_RUNNING)
        {
            MS_PmtProcessingComplete(xconnection);

            OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            if(sem_err != OS_NO_ERR)
            {
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
            else
            {
                hdi_status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
        }
        else
        {
            hdi_status = NOT_OK;
        }
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Xconnection = %d ",xconnection);

    return hdi_status;
}
#endif /* #if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) */

#if defined (SHIM_TRANSCODING_FEATURE) || defined (SHIM_LIVE_TO_NET_STREAMING)

HDI_STATUS HDI2MSSetBoundary (XCONNECTION xconnection, ULONG start_pos_in_ms, ULONG end_pos_in_ms)
{
    HDI_STATUS status = NOT_OK;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d start_pos_in_ms = %d end_pos_in_ms:%d", xconnection, start_pos_in_ms,end_pos_in_ms);
    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);


        if((hdi2ms_session_information->xconn_type != MS_XCON_TYPE_LOCAL_PLAYBACK)&&(hdi2ms_session_information->xconn_type!=MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
			&&(hdi2ms_session_information->xconn_type!= MS_XCON_TYPE_TRANSCODE_TO_DISK))
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Boundary is not appropriate for playback xconnection.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }
        MS_SetVirtualBoundaries(xconnection, start_pos_in_ms, end_pos_in_ms);
        status = OK;
        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    } while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",status);
    return status;
}
#endif

HDI_STATUS HDI2MSSetSpeed(XCONNECTION xconnection, LONG speed)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;
    VIDEO_STATE videoDecState;
    AUDIO_STATE audioDecState;
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d Speed = %d",xconnection,speed);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Speed can be set in MS_ITEM_PREPARED state */
        if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        /* There's a possibility of getting HDISetPlaySpeedXt(),
           after HDIStopPlayXt() due to race conditions - in which
           case Shim returns OK */
        if( (hdi2ms_session_information->ms_item_state == MS_ITEM_STOPPED)
#ifdef IP_VOD_SUPPORTED
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD)
#endif /* IP_VOD_SUPPORTED */
#ifdef SHIM_IP_OTT_PLAYBACK
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */

       )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            status = OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State STOPPED .. So returning OK for Xconn = %d ", xconnection);
            break;
        }

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
        COREResolveXconnectionXt(xconnection,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */


        SHIMGetVideoDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &videoDecState);

        SHIMGetAudioDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &audioDecState);

        if( (speed !=0 ) && (hdi2ms_session_information->bIsSHIMStoppedDecoders) && (hdi2ms_session_information->ms_item_state == MS_ITEM_RUNNING))
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Starting decoders for Xconn = %d, Videodecoder status=%d Audiodecoderstatus=%d speed:%d bIsSHIMStoppedDecoders :%d ", xconnection,videoDecState,audioDecState,speed,hdi2ms_session_information->bIsSHIMStoppedDecoders);
            if((status=StartDecoders(xconnection))==OK)
            {
                hdi2ms_session_information->bIsSHIMStoppedDecoders=FALSE;
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"StartDecoders failed!! when shim is trying to start the decoder which it has stopped earlier");
            }
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Xconn = %d, Videodecoder status=%d Audiodecoderstatus=%d speed:%d bIsSHIMStoppedDecoders :%d ", xconnection,videoDecState,audioDecState,speed,hdi2ms_session_information->bIsSHIMStoppedDecoders);
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_SetSpeed(xconnection, speed);
        }
        else
#endif
        {
            MS_SetSpeed(xconnection, speed);
        }
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
        if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
            )
        {
            status = ASYNCHRONOUS;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Returning ASYNC for Set Speed");
        }
        else
#endif /* SHIM_HTTP_ASYNC_INTERFACE_HANDLING */
        {
            OSSemPend(hdi2ms_session_information->sync_sem_Speed, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            if(sem_err != OS_NO_ERR)
            {
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
            else
            {
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
        }
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS HDI2MSSetPosition(XCONNECTION xconnection, MS_POSITION position,BOOLEAN bstartDecoders)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;
    VIDEO_STATE videoDecState;
    AUDIO_STATE audioDecState;
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d Position = %d",xconnection,position);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Position can be set in MS_ITEM_PREPARED state */

        if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT))
        {
           if(hdi2ms_session_information->ms_item_state == MS_ITEM_STATE_INVALID)
           {
               UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
               status = OK;
               MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
               break;
           }
        }
        else
        {
                if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
              {
                  UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                  status = OK;
                  MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
                  break;
              }
        }

        /* There's a possibility of getting HDISetPlayPositionXt(),
           after HDIStopPlayXt() due to race conditions - in which
           case Shim returns OK */
        if( ( hdi2ms_session_information->ms_item_state == MS_ITEM_STOPPED )
#ifdef IP_VOD_SUPPORTED
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD)
#endif /* IP_VOD_SUPPORTED */
#ifdef SHIM_IP_OTT_PLAYBACK
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */

       )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            status = OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State STOPPED for Xconn = %d ..", xconnection);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_SetPosition(xconnection, position);
        }
        else
#endif
        {
            MS_SetPosition(xconnection, position);
        }
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
        if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
           )
        {
            status = ASYNCHRONOUS;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Returning ASYNC for Set Position");
        }
        else
#endif /* SHIM_HTTP_ASYNC_INTERFACE_HANDLING */
        {
            OSSemPend(hdi2ms_session_information->sync_sem_Posit, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            if(sem_err != OS_NO_ERR)
            {
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
            else
            {
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
        }

            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* If the xconnection state is still running then start the decoder which
            was stopped becuase of EOF/BOF.. */
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
        COREResolveXconnectionXt(xconnection,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */


        SHIMGetVideoDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &videoDecState);

        SHIMGetAudioDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &audioDecState);

        if( hdi2ms_session_information->ms_item_state == MS_ITEM_RUNNING )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            if(bstartDecoders && hdi2ms_session_information->bIsSHIMStoppedDecoders)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Starting decoders for Xconn = %d,Videodecoderstatus=%d ,Audiodecoderstatus=%d bstartDecoders:%d bIsSHIMStoppedDecoders :%d ", xconnection,videoDecState,audioDecState,bstartDecoders,hdi2ms_session_information->bIsSHIMStoppedDecoders);
                if((status=StartDecoders(xconnection))==OK)
                {
                    hdi2ms_session_information->bIsSHIMStoppedDecoders=FALSE;
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"StartDecoders failed!! when shim is trying to start the decoder which it has stopped earlier");
                }

            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Xconn = %d, Videodecoder status=%d Audiodecoderstatus=%d, bIsSHIMStoppedDecoders :%d, bstartDecoders=%d ", xconnection,videoDecState,audioDecState,hdi2ms_session_information->bIsSHIMStoppedDecoders,bstartDecoders);
            }
        }
        else
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}

HDI_STATUS HDI2MSGetPosition(XCONNECTION xconnection, ULONG *position)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* In case of GetPosition() calls before RUNNING state,
           return the current position, so that playback resumes from the current position*/
        if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            *position = 0;
            status = OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State < RUNNING for .. Xconn = %d State = %d - Returning 0 & OK", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        /* In case of GetPosition() calls in STOPPED state,
           return NOT_OK - There's a possibility that these calls
           occur after HDIStopPlayXt(), because of race conditions */
        if( (hdi2ms_session_information->ms_item_state == MS_ITEM_STOPPED)
#ifdef IP_VOD_SUPPORTED
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD)
#endif /* IP_VOD_SUPPORTED */
         )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State = STOPPED for Xconn = %d - Why call GetPosition() ? ", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_GetPosition(xconnection);
        }
        else
#endif
        {
            MS_GetPosition(xconnection);
        }
        OSSemPend(hdi2ms_session_information->sync_sem_Posit, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;
        }
        else
        {
            status = OK;
            *position = hdi2ms_session_information->play_position;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}


HDI_STATUS HDI2MSGetSignedPlayPositonFromOffset(XCONNECTION xconnection,  MS_REF_POINT ref_point,LONG *position)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* In case of GetPosition() calls before RUNNING state,
           return the current position, so that playback resumes from the current position*/
        if( (hdi2ms_session_information->ms_item_state == MS_ITEM_STOPPED)
#if defined (IP_VOD_SUPPORTED)
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_CLIENT_VOD)
#elif defined (SHIM_ENABLE_ABR_CLEAR)
        && (hdi2ms_session_information->xconn_type != MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif /* IP_VOD_SUPPORTED */
         )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            *position = 0;
            status = OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State < RUNNING for .. Xconn = %d State = %d - Returning 0 & OK", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        MS_GetSignedPosition(xconnection, ref_point);

        OSSemPend(hdi2ms_session_information->sync_sem_Posit, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;
        }
        else
        {
            status = OK;
            *position = hdi2ms_session_information->play_position;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}

HDI_STATUS HDI2MSGetDuration(XCONNECTION xconnection)
{
#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || SHIM_IP_OTT_VOD_PLAYBACK */
    HDI_STATUS status = OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* In case of Getduration() calls before prepared state error should be returned since Itemconfigcomponent for all components should be called
        before calling the get duration */
        if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            status = NOT_OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State < RUNNING for .. Xconn = %d State = %d - Returning 0 & OK", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        if(hdi2ms_session_information->bIsdurationreq == TRUE )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            status = OK;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Xconn = %d State = %d already duration is requested", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);


        MS_GetDuration(xconnection);

       LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    hdi2ms_session_information->bIsdurationreq = TRUE;

       UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || SHIM_IP_OTT_VOD_PLAYBACK */

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}

HDI_STATUS HDI2MSGetDashSegTime(XCONNECTION xconnection, TTML_Segment_Timeline *ttml)
{
#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK)
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
    MS_DASH_SEGMENT_TIMELINE segment;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK)
    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(hdi2ms_session_information->xconn_type != MS_XCON_TYPE_PLAY_USER_CONTENT)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State < RUNNING for .. Xconn = %d State = %d - Returning 0 & OK", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        if(hdi2ms_session_information->ms_item_state < MS_ITEM_RUNNING)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM State < RUNNING for .. Xconn = %d State = %d - Returning 0 & OK", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        //pointer or value?
        XI64SetLong(&segment.segment_pts,ttml->segment_pts.high,ttml->segment_pts.low);
        MS_GetDashSegTime(xconnection,&segment);

        OSSemPend(hdi2ms_session_information->sync_sem_dash, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;
        }
        else
        {
            if(hdi2ms_session_information->dash_seg_timeline.ms_status == MS_STATUS_OK)
            {
                intptr_t high = 0;
                uintptr_t low = 0;

                XI64GetLong(&hdi2ms_session_information->dash_seg_timeline.segment_starttime, &high, &low);
                ttml->segment_start.high = (uint32_t)high;
                ttml->segment_start.low = (uint32_t)low;
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"segment starttime not found!!!");
            }
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}

HDI_STATUS HDI2MSReadDiagnosticsCallback(ABR_DIAGNOSTICS_REPORT *diag_report, XCONNECTION *xconn)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    MS_DIAGNOSTICS_INFO ms_diags = {0};
    XCONNECTION xconnection = *xconn;
    UBYTE sem_err = 0;


    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        if(hdi2ms_session_information->xconn_type != MS_XCON_TYPE_PLAY_USER_CONTENT)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not applicable for other content apart from nonts playback with Xconn = %d", xconnection);
            break;
        }
        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        memset(&ms_diags, 0, sizeof(MS_DIAGNOSTICS_INFO));
        MS_GetDiagnosticsInfo(xconnection,&ms_diags);

        OSSemPend(hdi2ms_session_information->sync_sem_diag, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;
        }
        else
        {
            if(hdi2ms_session_information->ms_diag_info.ms_status == MS_STATUS_OK)
            {
                if(diag_report != NULL)
                {
                    /* Pumping state (V/A/S) */
                    diag_report->ms_diags.video_buffer_pump_state = hdi2ms_session_information->ms_diag_info.video_buffer_pump_state;
                    diag_report->ms_diags.audio_buffer_pump_state = hdi2ms_session_information->ms_diag_info.audio_buffer_pump_state;
                    diag_report->ms_diags.subtitle_buffer_pump_state = hdi2ms_session_information->ms_diag_info.subtitle_buffer_pump_state;

                    /* Buffering state (V/A/S) */
                    diag_report->ms_diags.video_buffer_buffering_state = hdi2ms_session_information->ms_diag_info.video_buffer_buffering_state;
                    diag_report->ms_diags.audio_buffer_buffering_state = hdi2ms_session_information->ms_diag_info.audio_buffer_buffering_state;
                    diag_report->ms_diags.subtitle_buffer_buffering_state = hdi2ms_session_information->ms_diag_info.subtitle_buffer_buffering_state;

                    /* Buffer Size (V/A/S) */
                    diag_report->ms_diags.video_buffer_size = hdi2ms_session_information->ms_diag_info.video_buffer_size;
                    diag_report->ms_diags.audio_buffer_size = hdi2ms_session_information->ms_diag_info.audio_buffer_size;
                    diag_report->ms_diags.subtitle_buffer_size = hdi2ms_session_information->ms_diag_info.subtitle_buffer_size;

                    /* Buffer Usage (V/A/S) */
                    diag_report->ms_diags.video_buffer_used = hdi2ms_session_information->ms_diag_info.video_buffer_used;
                    diag_report->ms_diags.audio_buffer_used = hdi2ms_session_information->ms_diag_info.audio_buffer_used;
                    diag_report->ms_diags.subtitle_buffer_used = hdi2ms_session_information->ms_diag_info.subtitle_buffer_used;

                    /* Decoder Buffer Size (V/A/S) */
                    diag_report->ms_diags.decoder_buffer_size_video = hdi2ms_session_information->ms_diag_info.decoder_buffer_size_video;
                    diag_report->ms_diags.decoder_buffer_size_audio = hdi2ms_session_information->ms_diag_info.decoder_buffer_size_audio;
                    diag_report->ms_diags.decoder_buffer_size_subtitles = hdi2ms_session_information->ms_diag_info.decoder_buffer_size_subtitles;

                    /* Decoder Buffer Usage (V/A/S) */
                    diag_report->ms_diags.decoder_buffer_usage_video = hdi2ms_session_information->ms_diag_info.decoder_buffer_usage_video;
                    diag_report->ms_diags.decoder_buffer_usage_audio = hdi2ms_session_information->ms_diag_info.decoder_buffer_usage_audio;
                    diag_report->ms_diags.decoder_buffer_usage_subtitles = hdi2ms_session_information->ms_diag_info.decoder_buffer_usage_subtitles;

                    /* Last written/Decoded pts (V) */
                    diag_report->ms_diags.video_position_displayed_by_decoder = hdi2ms_session_information->ms_diag_info.last_position_displayed_by_video_decoder;
                    diag_report->ms_diags.video_position_written_to_decoder = hdi2ms_session_information->ms_diag_info.last_position_written_to_video_decoder;

                    /* Last written pts (A) */
                    diag_report->ms_diags.audio_position_written_to_decoder = hdi2ms_session_information->ms_diag_info.last_position_written_to_audio_decoder;

                    status = OK;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"diag_report should not be NULL!!!");
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ms diag not found!!!");
            }
        }
        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}


HDI_STATUS HDI2MSGetItemFlags(XCONNECTION xconnection, ULONG         *shim_ms_item_flags)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        *shim_ms_item_flags = hdi2ms_session_information->shim_ms_item_flags;

        status = OK;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}

HDI_STATUS HDI2MSGetItemState(XCONNECTION xconnection, MS_ITEM_STATE *item_state)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        *item_state = hdi2ms_session_information->ms_item_state;

        status = OK;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}

HDI_STATUS HDI2MSGetItemType(XCONNECTION xconnection, MS_XCON_TYPE *item_type)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d", xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        *item_type = hdi2ms_session_information->xconn_type;

        status = OK;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d ItemType = %d",status,*item_type);

    return status;
}

HDI_STATUS HDI2MSGetRecentStatus(XCONNECTION xconnection, MS_STATUS *ms_status)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        *ms_status = hdi2ms_session_information->ms_item_state;

        status = OK;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d MSStatus = %d", status, *ms_status);
    return status;
}

HDI_STATUS HDI2MSItemControlComponent(XCONNECTION xconnection,
                                      SHIM_HDI2MS_COMPONENT hdi2ms_component,
                                      ULONG enabled)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    XBOOL ms_enabled = XFALSE;
    SHIM_HDI2MS_STATE   compstate  = SHIM_HDI2MS_COMPONENT_STATE_DISABLE;
    MS_COMPONENT_TYPE ms_component;
    UBYTE os_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XConn = %d Comp = %d Enabled = %d", xconnection,
                        hdi2ms_component,
                        enabled);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Call Media Streamer only if this is a playback xconnection */
        if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
#ifdef METRO_IP_TUNING
            ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_LIVE)
#endif
#ifdef IP_VOD_SUPPORTED
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
#endif
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_OTT_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK  */
#ifdef SHIM_IP_UDP_MULTICAST
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /*  SHIM_IP_UDP_MULTICAST  */
#ifdef SHIM_TRANSCODING_FEATURE
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#endif/*SHIM_TRANSCODING_FEATURE*/
#ifdef SHIM_SYNC_AND_GO_FEATURE
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
	    || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */

            )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Entered the if loop!!!");

            /* Convert HDI types into MS types */
            if (enabled == TRUE)
            {
                ms_enabled = XTRUE;
                compstate  = SHIM_HDI2MS_COMPONENT_STATE_ENABLED;
            }

            /* For the supported component. */
            switch(hdi2ms_component)
            {
                case SHIM_HDI2MS_AUDIO:
                    ms_component = MS_COMPONENT_AUDIO;
                    hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].Comptype = SHIM_HDI2MS_AUDIO;
                    hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].TransState =  compstate;
                break;
                case SHIM_HDI2MS_VIDEO:
                    ms_component = MS_COMPONENT_VIDEO;
                    hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].Comptype = SHIM_HDI2MS_VIDEO;
                    hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].TransState =  compstate;
                break;
                default:
                    ms_component = MS_COMPONENT_TYPE_INVALID;
                break;
            }

            if( !(( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_EOF ) ||
             ( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_BOF )) )
            {
               ++hdi2ms_session_information ->sync_sem_count;
            }
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
            {
                if(Fusion_Playback_ItemControlComponent(xconnection, ms_enabled, ms_component) != MS_STATUS_OK)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemControlComponent - returned NOT_OK !!!");
                   /* This is for handling the sync problem between CORE calls stop video/audio and MS calls EOF where SHIM again tries to do stop video/audio */
                   switch(hdi2ms_component)
                   {
                       case SHIM_HDI2MS_AUDIO:
                           hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].TransState =  SHIM_HDI2MS_COMPONENT_STATE_INVALID;
                       break;
                       case SHIM_HDI2MS_VIDEO:
                           hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].TransState =  SHIM_HDI2MS_COMPONENT_STATE_INVALID;
                       break;
                       default:
                            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Invalid ms component");
                       break;
                   }
                   --hdi2ms_session_information ->sync_sem_count;
                    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                    break;
                }
            }
        else
#endif
        {
            if(MS_ItemControlComponent(xconnection, ms_enabled, ms_component) != MS_STATUS_OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemControlComponent - returned NOT_OK !!!");
               /* This is for handling the sync problem between CORE calls stop video/audio and MS calls EOF where SHIM again tries to do stop video/audio */
               switch(hdi2ms_component)
               {
                   case SHIM_HDI2MS_AUDIO:
                       hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].TransState =  SHIM_HDI2MS_COMPONENT_STATE_INVALID;
                   break;
                   case SHIM_HDI2MS_VIDEO:
                       hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].TransState =  SHIM_HDI2MS_COMPONENT_STATE_INVALID;
                   break;
                   default:
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Invalid ms component");
                   break;
               }
               --hdi2ms_session_information ->sync_sem_count;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }
         }
         /* Check whether this is for stoping the decoder in case of EOF or BOF during playback.
            during which we should not wait for notification from MS. */
            if( ( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_EOF ) ||
                ( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_BOF ) )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_ItemControlComponent - returned OK Since it is EOF/BOF special case!!!");
                hdi2ms_session_information->EOF_BOF_NotifiedToCore += 0x01;/* This will be notified to core if this flag is set. */
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                status = OK;
                break;
            }
			UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            OSSemPend(hdi2ms_session_information->sync_sem, 0, &os_err);

            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            if(os_err != OS_NO_ERR)
            {
                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }

            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"hdi2ms_session_information->ms_item_state  %d\n", hdi2ms_session_information->ms_item_state);
            /*Checking if the state requested is got,than it is success, this is put because due to High priority MS thread sometimes ,ms_status from control_component
             is changed from next error status from MS*/
            if(hdi2ms_session_information ->compinfo[hdi2ms_component].CurrState == compstate)
            {
                if(ms_enabled == XTRUE)
                {
                    if(ms_component == MS_COMPONENT_AUDIO)
                    {
                        hdi2ms_session_information -> shim_ms_item_flags  |= SHIM_MS_ITEM_CONTROL_ENABLE_AUDIO;
                    }
                    else if(ms_component == MS_COMPONENT_VIDEO)
                    {
                        hdi2ms_session_information -> shim_ms_item_flags  |= SHIM_MS_ITEM_CONTROL_ENABLE_VIDEO;
                    }
                }
                else
                {
                    if(ms_component == MS_COMPONENT_AUDIO)
                    {
                        hdi2ms_session_information -> shim_ms_item_flags  &= (~SHIM_MS_ITEM_CONTROL_ENABLE_AUDIO);
                    }
                    else if(ms_component == MS_COMPONENT_VIDEO)
                    {
                        hdi2ms_session_information -> shim_ms_item_flags  &= (~SHIM_MS_ITEM_CONTROL_ENABLE_VIDEO);
                    }
                }
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_ItemControlComponent()  shim_ms_item_flags 0x%x \n",hdi2ms_session_information->shim_ms_item_flags);
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_ItemControlComponent() Failed   shim_ms_item_flags  0x%x  for xconnection = %d\n",hdi2ms_session_information->shim_ms_item_flags,xconnection);
            }

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }
        else
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not a PLAY/CLIENT LIVE xconnection type !!!");
            break;
        }

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", status);

    return status;
}

HDI_STATUS HDI2MSGetXConVideoEncoding(XCONNECTION xconnection, SHIM_HDI2MS_COMPONENT_ENCODING *encoding)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);
    if (NULL == hdi2ms_session_information)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
        return NOT_OK;
    }

    LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    *encoding = hdi2ms_session_information->video_enc_type;

    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    return OK;
}



HDI_STATUS HDI2MSSetPids(XCONNECTION xconnection,SHIM_HDI2MS_COMPONENT type,uint32_t pid)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XConn = %d Comp = %d pid = %d ",xconnection,type,pid);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);
        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSSetPids(): Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        switch (type)
        {
            case SHIM_HDI2MS_AUDIO:
                hdi2ms_session_information->audio_pid = pid;
                status = OK;
                break;
            case SHIM_HDI2MS_VIDEO:
                hdi2ms_session_information->video_pid = pid;
                status = OK;
                break;
            case SHIM_HDI2MS_SUBTITLE:
                hdi2ms_session_information->subtitle_pid = pid;
                status = OK;
                break;
            default:
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSSetPids:: Invalid Component(%d) passed. ",type);
                break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

    }while (FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", status);
    return status;
}


HDI_STATUS HDI2MSItemConfigComponent(XCONNECTION xconnection,
                                     SHIM_HDI2MS_COMPONENT type,
                                     SHIM_HDI2MS_COMPONENT_ENCODING encoding,
                                     SHIM_HDI2MS_COMPONENT_OPERATION operation)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    MS_COMPONENT_TYPE ms_component;
    MS_COMPONENT_CONFIG_OPERATION ms_operation;
    MS_COMPONENT_ENCODING_TYPE ms_enc_type;
    UBYTE os_err;
    MS_XCON_TYPE  xconnType;         /* MS xConn Type */
    uint32_t pid=0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XConn = %d Comp = %d Encoding = %d Operation = %d",
                                                xconnection,
                                                type,
                                                encoding,
                                                operation);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Call Media Streamer only if this is a playback xconnection */
        if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
#ifdef METRO_IP_TUNING
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_LIVE)
#endif
#ifdef IP_VOD_SUPPORTED
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
#endif
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_OTT_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
#ifdef SHIM_TRANSCODING_FEATURE
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#endif/*SHIM_TRANSCODING_FEATURE*/
#ifdef SHIM_SYNC_AND_GO_FEATURE
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
	    || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
            )
        {
            xconnType = hdi2ms_session_information->xconn_type;
            switch(type)
            {
               case SHIM_HDI2MS_SUBTITLE:
                   pid = hdi2ms_session_information->subtitle_pid;
                   ms_component = MS_COMPONENT_SUBTITLES;
                   break;
               case SHIM_HDI2MS_AUDIO:
                   pid = hdi2ms_session_information->audio_pid;
                   ms_component = MS_COMPONENT_AUDIO;
                   break;
               case SHIM_HDI2MS_VIDEO:
                   pid = hdi2ms_session_information->video_pid;
                   ms_component = MS_COMPONENT_VIDEO;
                   break;
               default:
                   pid = 0;
                   ms_component = MS_COMPONENT_TYPE_INVALID;
                   break;
            }


            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);



            switch(operation)
            {
               case COMPONENT_CHANGE:
                   ms_operation = MS_COMPONENT_OPERATION_CHANGE;
                   break;
               case COMPONENT_ADD:
                   ms_operation = MS_COMPONENT_OPERATION_ADD;
                   break;
               case COMPONENT_REMOVE:
                   ms_operation = MS_COMPONENT_OPERATION_REMOVE;
                   break;
               case COMPONENT_REMOVE_ALL:
                   ms_operation = MS_COMPONENT_OPERATION_REMOVE_ALL;
                   break;
               case COMPONENT_UPDATE:
                   ms_operation = MS_COMPONENT_OPERATION_UPDATE;
                   break;
               default:
                   ms_operation = MS_COMPONENT_OPERATION_INVALID;
                   break;
            }

            switch(encoding)
            {
                case SHIM_HDI2MS_ENCODING_VIDEO_MPEG1:
                {
                    ms_enc_type =  MS_COMPONENT_ENC_VIDEO_MPEG1;
                }
                    break;
            case SHIM_HDI2MS_ENCODING_VIDEO_MPEG2:
                case SHIM_HDI2MS_ENCODING_VIDEO_MPEG2_HD:
                ms_enc_type = MS_COMPONENT_ENC_VIDEO_MPEG2;
                break;
            case SHIM_HDI2MS_ENCODING_VIDEO_MPEG4:
                case SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_HD:
                ms_enc_type = MS_COMPONENT_ENC_VIDEO_MPEG4;
                break;
	    case SHIM_HDI2MS_ENCODING_VIDEO_HEVC:
		ms_enc_type = MS_COMPONENT_ENC_VIDEO_HEVC;
		break;
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            case SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_P2:
                ms_enc_type = MS_COMPONENT_ENC_VIDEO_MPEG4_P2;
                break;

            case SHIM_HDI2MS_ENCODING_VIDEO_VC1:
                ms_enc_type = MS_COMPONENT_ENC_VIDEO_VC1;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_MPEG_ISO:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_MPEG_ISO;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_AAC_ADTS:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_AAC_LOAS:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_AAC_LOAS;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_AC3:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_AC3;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_DTS:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_DTS;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_AC3_PLUS:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_AC3_PLUS;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_DOLBY_TRUE_HD:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_DOLBY_TRUE_HD;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_WMA9:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_WMA9;
                break;

            case SHIM_HDI2MS_ENCODING_AUDIO_WMA_PRO:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_WMA_PRO;
                break;
            case SHIM_HDI2MS_ENCODING_SUBTITLE_TTML:
                ms_enc_type =  MS_COMPONENT_ENC_SUBS_TTML;
                break;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

            case SHIM_HDI2MS_ENCODING_AUDIO_ANY:
                ms_enc_type = MS_COMPONENT_ENC_AUDIO_ANY;
                break;

             case SHIM_HDI2MS_ENCODING_SUBTITLE:
             {
                 ms_enc_type =  MS_COMPONENT_ENC_VIDEO_MPEG1;
             }
                 break;

            default:
                ms_enc_type = MS_COMPONENT_ENC_TYPE_INVALID;
                break;
            }

            if(ms_operation == MS_COMPONENT_OPERATION_REMOVE )
            {
                if(ms_component ==MS_COMPONENT_AUDIO )
                {
                    if(!(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_AUDIO))
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Trying Removing Audio component which was not added  No action is taken  xonnection %d \n",xconnection);
                        status=OK;
                        break;
                    }
                }
                else if(ms_component ==MS_COMPONENT_VIDEO )
                {
                    if(!(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_VIDEO))
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Trying Removing Video component which was not added   No action is taken  xconnection %d",xconnection);
                        status=OK;
                        break;
                    }
                }
                else if(ms_component ==MS_COMPONENT_SUBTITLES )
                {
                    if(!(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE))
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Trying Removing Subtitle component which was not added   No action is taken  xconnection %d",xconnection);
                        status=OK;
                        break;
                    }
                }
            }
            else if(ms_operation == MS_COMPONENT_OPERATION_REMOVE_ALL)
            {
                if(!(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_AUDIO) &&
                    !(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_VIDEO)&&
                   !(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE))
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent : WARNING Trying to Remove ALL But No component was not added.. No action is taken  .. xconnection %d\n ",xconnection);
                    status=OK;
                    break;
                }
            }
            /*warnings*/
            if(ms_operation == MS_COMPONENT_OPERATION_ADD )
            {
                if(ms_component ==MS_COMPONENT_AUDIO)
                {
                    if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_AUDIO)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Adding Audio component , Already An audio component was  added  xonnection %d \n",xconnection);
                        status=NOT_OK;
                        break;
                    }
                }
                else if(ms_component ==MS_COMPONENT_VIDEO)
                {
                    if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_VIDEO)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Adding Video component , Already An Video component was  added  xonnection %d \n",xconnection);
                        status=NOT_OK;
                        break;
                    }
                }
                else if(ms_component ==MS_COMPONENT_SUBTITLES)
                {
                    if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Adding Subtitle component , Already An Subtitle component was  added  xonnection %d \n",xconnection);
                        status=NOT_OK;
                        break;
                    }
                }
            }
            if(ms_operation == MS_COMPONENT_OPERATION_CHANGE )
            {
                if(ms_component !=MS_COMPONENT_SUBTITLES)
                {
                    /*changing component of Audio Video pids not supported*/
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent: WARNING Audio Video Change component not supported xonnection %d \n",xconnection);
                    status=NOT_OK;
                    break;
                }
                else
                {
                    /*changing component Supported only for subtitle pids*/
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDI2MSItemConfigComponent  changing subtitle component for subtitile for xconn = %d \n",xconnection);
                }
            }

            if (
            ((xconnType == MS_XCON_TYPE_LOCAL_PLAYBACK)
            #ifdef SHIM_IP_HTTP_TS_PLAYBACK
            || (xconnType == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
            #endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            || (xconnType == MS_XCON_TYPE_PLAY_USER_CONTENT)
            || (xconnType == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_OTT_PLAYBACK
              || (xconnType == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
              || (xconnType == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || (xconnType == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || (xconnType == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
#ifdef SHIM_TRANSCODING_FEATURE
            || (xconnType == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#endif/*SHIM_TRANSCODING_FEATURE*/
#ifdef SHIM_SYNC_AND_GO_FEATURE
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
            || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
            )
            && ((ms_operation == MS_COMPONENT_OPERATION_ADD)||(ms_operation == MS_COMPONENT_OPERATION_CHANGE)
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            ||(ms_operation == MS_COMPONENT_OPERATION_UPDATE)
#endif
             ))
            {
                MS_COMPONENT_PARAMS_BAG  ms_params;
                ms_params.available_params_bitmask = MS_COMPONENT_PARAM_TYPE_ENC_TYPE | MS_COMPONENT_PARAM_TYPE_PID;
                ms_params.pid = pid;
                ms_params.enc_type = ms_enc_type;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
                {
                    if(Fusion_Playback_ItemConfigComponent(xconnection, ms_operation, ms_component, &ms_params) != MS_STATUS_OK)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemConfigComponent - returned NOT_OK !!!");
                        break;
                    }
                }
                else
#endif
                {
                    if(MS_ItemConfigComponentEx(xconnection, ms_operation, ms_component, &ms_params) != MS_STATUS_OK)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemConfigComponent - returned NOT_OK !!!");
                        break;
                    }
                }
            }
            else
            {
                MS_COMPONENT_PARAMS_BAG  ms_params;
                ms_params.available_params_bitmask = MS_COMPONENT_PARAM_TYPE_ENC_TYPE;
                ms_params.enc_type = ms_enc_type;
                ms_params.pid = 0;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
                {
                    if(Fusion_Playback_ItemConfigComponent(xconnection, ms_operation, ms_component) != MS_STATUS_OK)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemConfigComponent - returned NOT_OK !!!");
                        break;
                    }
                }
                else
#endif
                {
                    if(MS_ItemConfigComponentEx(xconnection, ms_operation, ms_component, &ms_params) != MS_STATUS_OK)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemConfigComponent - returned NOT_OK !!!");
                        break;
                    }
                }
            }

            OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &os_err);

            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

            if(os_err != OS_NO_ERR)
            {
                /* We use this for indicating timeout from MS - Is this a
                   good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                /* We are storing the video encoding type, which will be needed during the removal of the video
                component */
                if ((COMPONENT_ADD == operation) && (SHIM_HDI2MS_VIDEO == type))
                {
                     hdi2ms_session_information->video_enc_type = encoding;
                }

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }

            if(MS_STATUS_OK == hdi2ms_session_information->ms_status)
            {
                if(ms_operation == MS_COMPONENT_OPERATION_ADD)
                {
                    if(ms_component ==MS_COMPONENT_VIDEO  )
                    {
                        hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_CONFIG_ADD_VIDEO;
                    }
                    else if(ms_component ==MS_COMPONENT_AUDIO)
                    {
                        hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_CONFIG_ADD_AUDIO;
                    }
                    else if(ms_component ==MS_COMPONENT_SUBTITLES)
                    {
                        hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE;
                    }
                }
                else if(ms_operation == MS_COMPONENT_OPERATION_CHANGE)
                {
                    if(ms_component ==MS_COMPONENT_SUBTITLES)
                    {
                        /* Set or reset based on pid validity
                         * As of now without consider that we are doing adding component. */
                        hdi2ms_session_information->shim_ms_item_flags |= SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE;
                    }
                 }
                else if(ms_operation == MS_COMPONENT_OPERATION_REMOVE)
                {
                    if(ms_component ==MS_COMPONENT_VIDEO  )
                    {
                        hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_VIDEO);
                    }
                    else if(ms_component ==MS_COMPONENT_AUDIO)
                    {
                        hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_AUDIO);
                    }
                    else if(ms_component ==MS_COMPONENT_SUBTITLES)
                    {
                        hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE);
                    }
                }
                else if(ms_operation == MS_COMPONENT_OPERATION_REMOVE_ALL)
                {
                    hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_VIDEO);
                    hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_AUDIO);
                    hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE);
                }
                status = OK;
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ItemConfigComponent() Failed   shim_ms_item_flags  0x%x  for xconnection = %d\n",hdi2ms_session_information->shim_ms_item_flags,xconnection);
            }

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }
        else
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Not a PLAY/CLIENT LIVE xconnection type !!!");
            break;
        }

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", status);

    return status;
}

#ifdef SHIM_IP_UDP_MULTICAST
HDI_STATUS  HDI2MSUpdateMulticastAddress(XCONNECTION xconnection, ACTION_TYPE action, IP_ADDRESS_FILTER_LIST* addr_filter_list_p)
{


    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = OK;
    MS_MULTICAST_ACTION ms_action;
    MS_MULTICAST_ADDR  *ip_addr_list = NULL;
    unsigned int addr_array_size = 0;
    int ip_addr_count;
    UBYTE sem_err;
    USHORT port = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            status = NOT_OK;
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            status = NOT_OK;
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
        {

            switch(action)
            {
                case ADD:
                    /* ADD IP GROUP */
                    ms_action = MS_MULTICAST_ACTION_ADD;
                    addr_array_size = addr_filter_list_p->list_num;
                    ip_addr_list = (MS_MULTICAST_ADDR *)malloc(sizeof(MS_MULTICAST_ADDR) * addr_array_size);

                    for(ip_addr_count = 0; ip_addr_count < addr_filter_list_p->list_num; ip_addr_count++)
                    {

                        /* Set the source and destination IP address depending on filter type. */
                        if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_SRC ) /* If it is of source Only */
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_port_num ;
                        }
                        else if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_DST)
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_port_num ;
                        }
                        else if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_SRC_DST)
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_port_num ;

                        }
                        else
                        {
                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unknown filter type = %d\n",addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask);
                            status = NOT_OK;
                            break;
                        }

                    }
                    break;

                case REMOVE:
                    /* REMOVE IP GROUP */
                    ms_action = MS_MULTICAST_ACTION_REMOVE;
                    addr_array_size = addr_filter_list_p->list_num;
                    ip_addr_list = (MS_MULTICAST_ADDR *)malloc(sizeof(MS_MULTICAST_ADDR) * addr_array_size);

                    for(ip_addr_count = 0; ip_addr_count < addr_filter_list_p->list_num; ip_addr_count++)
                    {

                        /* Set the source and destination IP address depending on filter type. */
                        if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_SRC ) /* If it is of source Only */
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_port_num ;
                        }
                        else if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_DST)
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].dst_port_num ;
                        }
                        else if( addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask == IP_FILTER_MASK_SRC_DST)
                        {
                            sprintf(ip_addr_list[ip_addr_count].ip_address, "%d.%d.%d.%d", addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[0],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[1],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[2],addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_ip_addr[3]);
                            port = addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].src_port_num ;
                        }
                        else
                        {
                            IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unknown filter type = %d\n",addr_filter_list_p->ip_address.ipv4_list[ip_addr_count].mask);
                            status = NOT_OK;
                            break;
                        }

                    }

                    break;

                case REMOVE_ALL:
                    /* REMOVE ALL IP GROUPS */
                    ms_action =  MS_MULTICAST_ACTION_REMOVE_ALL;
                    addr_array_size = 0;
                    break;

                default:
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Action Type Passed by CORE, Action = %d",action);
                    status = NOT_OK;
                    break;
            }

            if(status == OK)
            {
                MS_UpdateMulticastAddresses (xconnection,ms_action, ip_addr_list, addr_array_size,port);

                OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

                if(sem_err != OS_NO_ERR)
                {
                    LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                    hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                    hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"hdi2ms_session_information->ms_item_state  %d\n", hdi2ms_session_information->ms_item_state);
                    if(MS_STATUS_OK == hdi2ms_session_information->ms_status)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_UpdateMulticastAddresses()  shim_ms_item_flags 0x%x \n",hdi2ms_session_information->shim_ms_item_flags);
                    }
                    else
                    {
                        status = NOT_OK;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS_UpdateMulticastAddresses() Failed   shim_ms_item_flags  0x%x  for xconnection = %d\n",hdi2ms_session_information->shim_ms_item_flags,xconnection);
                    }
                }

            }

        }
    }while(FALSE);

    if( ip_addr_list != NULL )
    {
        free(ip_addr_list);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}
#endif
HDI_STATUS HDI2MSStopItem(XCONNECTION xconnection)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d",xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        if((hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED)
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) || defined (SHIM_LIVE_TO_NET_STREAMING) || defined(SHIM_PLAY_FROM_NETWORK_STREAMING) || defined(SHIM_PVR_WITH_DRM)
           || (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED_LEVEL_2)
#endif /* SHIM_IP_OTT_PLAYBACK | SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
           || (hdi2ms_session_information->ms_item_state == MS_ITEM_PREPARED_LEVEL_3)
#endif
           || (hdi2ms_session_information->prev_ms_item_state < MS_ITEM_RUNNING )

              )
        {
#ifdef SHIM_LIVE_TO_NET_STREAMING
            if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)
            && (hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_RUN_CALLED))
            {
                MS_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Stop to be Done as Run call made before Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
                /* not to break contine calling MS_Stop */
            }
            else
#endif /* SHIM_LIVE_TO_NET_STREAMING */
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Since Item is in prepared state it is corerct return OK");
                status=OK;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }
        }
        else if(hdi2ms_session_information->ms_item_state < MS_ITEM_RUNNING)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not RUNNING.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

#ifdef SHIM_LIVE_TO_NET_STREAMING
        /* Clear the RUN Called flag so that we will signal semaphore in ms callback,
         * This also can have problems but no options right now, as MS is not
         * telling ITEM ERROR is coming for which MS Call */
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)
        {
            hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_RUN_CALLED);
        }
#endif /* SHIM_LIVE_TO_NET_STREAMING */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
        {
            Fusion_Playback_Stop(xconnection);
        }
        else
#endif
        {
            MS_StopItem(xconnection);
        }
        OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            break;
        }

        if(hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_STOPPED but received %d !!!", hdi2ms_session_information->ms_item_state);
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
    #ifdef IP_VOD_SUPPORTED
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
        {
            status = IPFEStop(hdi2ms_session_information->device_info.producer);
            if(status != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEStop failed !!!");
            }
        }
    #endif

        status = OK;

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);

    return status;
}
#ifdef ENABLE_BDL_SUPPORT
HDI_STATUS HDI2MSFreeItem(XCONNECTION xconnection)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d ", xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* Don't Call Media Streamer  if this is not a BDL record xconnection */
        if( hdi2ms_session_information->xconn_type != MS_XCON_TYPE_LOCAL_BDL_RECORD)
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            status = FEATURE_NOT_SUPPORTED;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Unexpected xconn type (%#x) for HDI2MSFreeItem ",hdi2ms_session_information->xconn_type);
            break;
        }

        if((hdi2ms_session_information->ms_item_state != MS_ITEM_PREPARED) &&
            (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED)&&
            (hdi2ms_session_information->ms_item_state != MS_ITEM_UNSOLICITED_ERROR))
        {
            if (((hdi2ms_session_information->ms_item_state == MS_ITEM_ERROR) &&
                (hdi2ms_session_information->prev_ms_item_state != MS_ITEM_STOPPED) &&
                (hdi2ms_session_information->prev_ms_item_state != MS_ITEM_PREPARED) &&
                (hdi2ms_session_information->prev_ms_item_state != MS_ITEM_RUNNING))
                || (hdi2ms_session_information->ms_item_state != MS_ITEM_ERROR))
            {
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM can't be clsoed in this state :: Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
                break;
            }
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        status = SHIM_FreeRecordItem(xconnection, hdi2ms_session_information);
        if(status != OK)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error In SHIM_FreeRecordItem");
            break;
        }

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
    }while (0);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d", status);

    return status;
}


HDI_STATUS  SHIM_FreeRecordItem(XCONNECTION xconnection, SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information)
{
    UBYTE sem_err;
    HDI_STATUS status = OK;

    do
    {

        MS_FreeItem(xconnection,"level=\"1\"");

        OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if(sem_err != OS_NO_ERR)
        {
            /* We use this for indicating timeout from MS - Is this a
            good practise? */
            hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
            hdi2ms_session_information->ms_status = MS_STATUS_LAST;

            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sync Sem timedout %d ItemState = %d!!!", hdi2ms_session_information->ms_item_state);

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            break;
        }

        if(hdi2ms_session_information->ms_item_state != MS_ITEM_FREED)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_FREED but received %d !!!", hdi2ms_session_information->ms_item_state);
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            break;
        }
        else
        {
            hdi2ms_session_information->prev_ms_item_state = MS_ITEM_FREED;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        status = shim_deallocate_record_device(hdi2ms_session_information->device_info.demux);
        if(status != OK)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error In releasing the demux record resources");
            break;
        }

        }while(0);
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d", status);
    return status;
}

#endif  /* #ifdef ENABLE_BDL_SUPPORT */
HDI_STATUS HDI2MSCloseItem(XCONNECTION xconnection)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d ", xconnection);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if((hdi2ms_session_information->ms_item_state != MS_ITEM_OPENED) &&
         (hdi2ms_session_information->ms_item_state != MS_ITEM_PREPARED) &&
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) || defined(SHIM_TRANSCODING_FEATURE) || defined (SHIM_LIVE_TO_NET_STREAMING) || defined(SHIM_PLAY_FROM_NETWORK_STREAMING) || defined(SHIM_PVR_WITH_DRM)
         (hdi2ms_session_information->ms_item_state != MS_ITEM_PREPARED_LEVEL_2) &&
#endif /* SHIM_IP_OTT_PLAYBACK | SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
           (hdi2ms_session_information->ms_item_state != MS_ITEM_PREPARED_LEVEL_3)  &&
#endif

         (hdi2ms_session_information->ms_item_state != MS_ITEM_ERROR) &&
        (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED)&&
        (hdi2ms_session_information->ms_item_state != MS_ITEM_UNSOLICITED_ERROR))

        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM can't be clsoed in this state :: Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
            break;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);



    #ifdef IP_VOD_SUPPORTED
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
        {
            status = IPFEClose(hdi2ms_session_information->device_info.producer);
            if(status != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IPFEClose failed!!!");
            }
            else
            {
                if(hdi2ms_session_information->socket_list != NULL)
                {
                    SHIM_IP_NET_SOCKET_LIST *sock_list, *sock_list1;
                    for(sock_list = hdi2ms_session_information->socket_list, sock_list1 = sock_list->next; sock_list1 != NULL; sock_list = sock_list1, sock_list1 = sock_list1->next)
                    {
                        free(sock_list);
                    }
                    free(sock_list);
                    hdi2ms_session_information->socket_list = NULL;
                }
            }
        }
#endif
#ifdef ENABLE_BDL_SUPPORT
        if(MS_XCON_TYPE_LOCAL_BDL_RECORD == hdi2ms_session_information->xconn_type)
        {
            if ((hdi2ms_session_information->prev_ms_item_state >= MS_ITEM_PREPARED) &&
                (hdi2ms_session_information->prev_ms_item_state <= MS_ITEM_STOPPED))
            {
                status = SHIM_FreeRecordItem(xconnection, hdi2ms_session_information);
                if(status != OK)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error In SHIM_FreeRecordItem");
                    /* Shall not break and stop the execution */
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error In SHIM_FreeRecordItem");
            }
        }
#endif

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Before closing MS_CloseItem shim_ms_item_flags =0x%x for xonnection = %d \n" , hdi2ms_session_information->shim_ms_item_flags,xconnection);
        /*check if the Item is  Openend  before closing*/
        if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_OPEN)
        {
#ifdef SHIM_LIVE_TO_NET_STREAMING
            /* Clear the RUN Called flag so that we will signal semaphore in ms callback,
             * This also can have problems but no options right now, as MS is not
             * telling ITEM ERROR is coming for which MS Call */
            if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)
            {
                hdi2ms_session_information->shim_ms_item_flags &= (~SHIM_MS_ITEM_RUN_CALLED);
            }
#endif /* SHIM_LIVE_TO_NET_STREAMING */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            if((hdi2ms_session_information->bIsFusionRecording) == TRUE)
            {
                Fusion_Playback_Close(xconnection);
            }
            else
#endif
            {
                MS_CloseItem(xconnection);
            }
            OSSemPend(hdi2ms_session_information->sync_sem, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

            if(sem_err != OS_NO_ERR)
            {
                /* We use this for indicating timeout from MS - Is this a
                good practise? */
                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sync Sem timedout %d ItemState = %d!!!", hdi2ms_session_information->ms_item_state);

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }

            if(hdi2ms_session_information->ms_item_state != MS_ITEM_CLOSED)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Expected MS_ITEM_CLOSED but received %d !!!", hdi2ms_session_information->ms_item_state);
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                break;
            }
            else
            {
                hdi2ms_session_information->prev_ms_item_state = MS_ITEM_CLOSED;
            }

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            /*  if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK && hdi2ms_session_information->bIsSHIMStoppedDecoders==TRUE)
            {
                hdi2ms_session_information->bIsSHIMStoppedDecoders=FALSE;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Clearing the bIsSHIMStoppedDecoders flag while closing the playback file");

            }*/

        }

#ifdef PVR_SUPPORTED

        /* Release the demux record resources. */
        if(MS_XCON_TYPE_LOCAL_RECORD == hdi2ms_session_information->xconn_type
#ifdef SHIM_LIVE_TO_NET_STREAMING
            ||(MS_XCON_TYPE_LIVE_TO_NET == hdi2ms_session_information->xconn_type)
            ||(MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == hdi2ms_session_information->xconn_type)
#endif
            ||(MS_XCON_TYPE_PLAYBACK_TO_NETWORK == hdi2ms_session_information->xconn_type)
            ||(MS_XCON_TYPE_PLAYBACK_TO_CD == hdi2ms_session_information->xconn_type)
            ||(MS_XCON_TYPE_USB_CAM_LIVE == hdi2ms_session_information->xconn_type)
            )
        {
            status = shim_deallocate_record_device(hdi2ms_session_information->device_info.demux);
            if(status != OK)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Error In releasing the demux record resources");
                break;
            }
        }
#endif

        DestroyHdi2MsSession(xconnection);

        status = OK;

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d", status);

    return status;
}

static HDI_STATUS InitHdi2MsSessions(void)
{
    HDI_STATUS status = NOT_OK;
    UBYTE i = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Initialising HDI2MS sessions ");

    if(NULL == hdi2ms_session_info_lock)
    {
        hdi2ms_session_info_lock = OSSemCreate(1);

        if(hdi2ms_session_info_lock)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully created LOCK for HDI2MS_SESSIONS !!! ");
        }
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LOCK already created, So ignoring !!! ");
    }

    for (; i < SHIM_MAX_HDI2MS_XCONNECTIONS; i++)
    {
        /* Search for an unused session handle */
        hdi2ms_session_info[i].xconnection = XCONNECTION_INVALID;
        hdi2ms_session_info[i].sync_sem = OSSemCreate(0);

        if(hdi2ms_session_info[i].sync_sem != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to create sync_sem semaphore !!! ");
            status = NOT_OK;
        }
        /* Create the semaphore which is required for hadling speed changes.*/
        hdi2ms_session_info[i].sync_sem_Speed = OSSemCreate(0);
        if(hdi2ms_session_info[i].sync_sem_Speed != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create sync_sem_Speed semaphore !!! ");
            status = NOT_OK;
        }
        /* Create the semaphore which is required for hadling the position.*/
        hdi2ms_session_info[i].sync_sem_Posit = OSSemCreate(0);
        if(hdi2ms_session_info[i].sync_sem_Posit != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create semaphore sync_sem_Posit !!! ");
            status = NOT_OK;
        }
        /* Create the semaphore which is required for hadling dash segment time.*/
        hdi2ms_session_info[i].sync_sem_dash = OSSemCreate(0);
        if(hdi2ms_session_info[i].sync_sem_dash != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create sync_sem_dash semaphore !!! ");
            status = NOT_OK;
        }
        /* Create the semaphore which is required for handling ms diagnostic params fetch.*/
        hdi2ms_session_info[i].sync_sem_diag = OSSemCreate(0);
        if(hdi2ms_session_info[i].sync_sem_diag != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create sync_sem_diag semaphore !!! ");
            status = NOT_OK;
        }
        /* This is used for updating the individual data structure of Xconnection. */
        hdi2ms_session_info[i].MS_Session_Lock = OSSemCreate(1);
        if(hdi2ms_session_info[i].MS_Session_Lock != 0)
        {
            status = OK;
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to create MS_Session_Lock semaphore !!! ");
            status = NOT_OK;
        }
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d", status);

    return status;
}

static SHIM_HDI2MS_SESSION_INFO* CreateHdi2MsSession(XCONNECTION xconnection, MS_XCON_TYPE xcon_type)
{
    SHIM_HDI2MS_SESSION_INFO* free_session = NULL;
    UBYTE i = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d XconType = %d", xconnection, xcon_type);

    LOCK_HDI2MS_INFO_DATA_STRUCT();

    for (; i < SHIM_MAX_HDI2MS_XCONNECTIONS; i++)
    {
        /* Search for an unused session handle */
        if (hdi2ms_session_info[i].xconnection == XCONNECTION_INVALID)
        {
            hdi2ms_session_info[i].xconnection = xconnection;
            hdi2ms_session_info[i].xconn_type  = xcon_type;
            hdi2ms_session_info[i].shim_ms_item_flags  = 0;  /*set the flasg to 0*/
            hdi2ms_session_info[i].ms_item_state = MS_ITEM_STATE_INVALID;
            hdi2ms_session_info[i].prev_ms_item_state = MS_ITEM_STATE_INVALID;
            hdi2ms_session_info[i].packet_size = 0;
            hdi2ms_session_info[i].buffer_size = 0;
            hdi2ms_session_info[i].ms_request_string = NULL;
            hdi2ms_session_info[i].play_position = 0;
            hdi2ms_session_info[i].play_speed = SHIM_MS_NORMAL_SPEED;
            hdi2ms_session_info[i].device_info.consumer = SHIM_INVALID_DEVICE_NO;
            hdi2ms_session_info[i].device_info.producer = SHIM_INVALID_DEVICE_NO;
            hdi2ms_session_info[i].device_info.demux = SHIM_INVALID_DEVICE_NO;
            hdi2ms_session_info[i].flags = 0;
            hdi2ms_session_info[i].EOF_BOF_NotifiedToCore = 0;
            hdi2ms_session_info[i].bIsSHIMStoppedDecoders=FALSE;
            hdi2ms_session_info[i].audio_pid =0;
            hdi2ms_session_info[i].video_pid =0;
         hdi2ms_session_info[i].bIsdurationreq = FALSE;
         hdi2ms_session_info[i].play_duration = 0;
            hdi2ms_session_info[i].usbdataReadyCallback = NULL;
            hdi2ms_session_info[i].drm_license_identifier = NULL;
            hdi2ms_session_info[i].sync_sem_count = 0;

            /*Resetting the compinfo*/
            memset(hdi2ms_session_info[i].compinfo,0x0,sizeof(hdi2ms_session_info[i].compinfo));
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            hdi2ms_session_info[i].bIsFusionRecording = FALSE;
#endif


#ifdef IP_VOD_SUPPORTED
            hdi2ms_session_info[i].streaming_ended = FALSE;
#endif
            XI64SetLong(&hdi2ms_session_info[i].pmt_packet_number, 0, 0);

            /*Resetting the ms_diag_info*/
            memset(&hdi2ms_session_info[i].ms_diag_info, 0x0, sizeof(hdi2ms_session_info[i].ms_diag_info));
            free_session = &hdi2ms_session_info[i];
            break;
        }
    }

    UNLOCK_HDI2MS_INFO_DATA_STRUCT();

    if(i >= SHIM_MAX_HDI2MS_XCONNECTIONS)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No Free HDI2MS sessions !! ");
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %#x", free_session);

    return free_session;
}

 SHIM_HDI2MS_SESSION_INFO* MapxConnectionToHdi2MsSession(XCONNECTION xconnection)
{
    SHIM_HDI2MS_SESSION_INFO *hdi2ms_session = NULL;
    UBYTE i = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d", xconnection);

    LOCK_HDI2MS_INFO_DATA_STRUCT();

    for(; i < SHIM_MAX_HDI2MS_XCONNECTIONS; i++)
    {
        if (hdi2ms_session_info[i].xconnection == xconnection)
        {
            hdi2ms_session = &hdi2ms_session_info[i];
            break;
        }
    }

    UNLOCK_HDI2MS_INFO_DATA_STRUCT();

    if(i >= SHIM_MAX_HDI2MS_XCONNECTIONS)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI2MS session for xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %#x", hdi2ms_session);

    return hdi2ms_session;
}

static void DestroyHdi2MsSession(XCONNECTION xconnection)
{
    UBYTE i = 0;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d", xconnection);

    LOCK_HDI2MS_INFO_DATA_STRUCT();

    for (; i < SHIM_MAX_HDI2MS_XCONNECTIONS; i++)
    {
        if (hdi2ms_session_info[i].xconnection == xconnection)
        {
            hdi2ms_session_info[i].xconnection = XCONNECTION_INVALID;
            hdi2ms_session_info[i].ms_item_state = MS_ITEM_STATE_INVALID;
            if(hdi2ms_session_info[i].drm_license_identifier != NULL)
            {
               free(hdi2ms_session_info[i].drm_license_identifier);
               hdi2ms_session_info[i].drm_license_identifier = NULL;
            }
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
            hdi2ms_session_info[i].ip_event_callback = NULL;
#endif
            break;
        }
    }

    UNLOCK_HDI2MS_INFO_DATA_STRUCT();

    if(i >= SHIM_MAX_HDI2MS_XCONNECTIONS)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to free HDI2MS session associated with xconnection %d !! ", xconnection);
    }
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"VOID");

    return;
}

static void MS2HDINotifyState(XCONNECTION xconnection, MS_STATUS status, MS_ITEM_STATE state)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_PL_FILE_ERROR_XT file_error_pld;
#ifdef ENABLE_BDL_SUPPORT
    HDISHIM_PL_REMUX_RESET remux_reset_pld;
#endif
    OS_STATUS osStatus;
#ifdef SHIM_LIVE_TO_NET_STREAMING
    MS_ITEM_STATE pre_ms_item_state = MS_ITEM_STATE_INVALID;
    BOOLEAN signal_sem = TRUE;
#endif /* SHIM_LIVE_TO_NET_STREAMING */

    if (XCONNECTION_INVALID == xconnection)
    {
        return;
    }

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"XConn = %d Status = %d ItemState = %d", xconnection, status, state);

    if (hdi2ms_session_information != NULL)
    {
        switch (state)
        {
            case MS_ITEM_RUNNING: /* Fall Through - Intentional */
#ifdef METRO_IP_TUNING
                PostIPLockEventToCore(xconnection);
#endif
            case MS_ITEM_STOPPED:
            case MS_ITEM_OPENED:
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)||defined (SHIM_TRANSCODING_FEATURE) ||defined(SHIM_LIVE_TO_NET_STREAMING) ||defined (SHIM_PLAY_FROM_NETWORK_STREAMING) || defined(SHIM_PVR_WITH_DRM)
            case MS_ITEM_PREPARED_LEVEL_2:
#if defined (SHIM_PLAY_FROM_NETWORK_STREAMING)
            case MS_ITEM_PREPARED_LEVEL_3:
#endif
#endif /* SHIM_IP_OTT_PLAYBACK | SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef ENABLE_BDL_SUPPORT
            case MS_ITEM_FREED:
#endif
            case MS_ITEM_CLOSED:
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                hdi2ms_session_information->ms_item_state = state;
                hdi2ms_session_information->ms_status = status;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[see matching case] =%d",state);

#ifdef SHIM_LIVE_TO_NET_STREAMING
                /* Live to net case no need to signal sem when running is coming as we are not waiting in sem */
                if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET && state == MS_ITEM_RUNNING)
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Do nothing as we are not waiting in sem for run request XConn = %d", xconnection);
                }
                else
#endif /* SHIM_LIVE_TO_NET_STREAMING */
                {
                    OSSemPost(hdi2ms_session_information->sync_sem);
                }
            break;

            case MS_ITEM_PREPARED:
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                if( MS_XCON_TYPE_PLAY_USER_CONTENT != hdi2ms_session_information ->xconn_type
			&& MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD != hdi2ms_session_information ->xconn_type )
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                {
                    LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                    hdi2ms_session_information->ms_item_state = state;
                    hdi2ms_session_information->ms_status = status;
                    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[PREPARED] =%d",state);
                    OSSemPost(hdi2ms_session_information->sync_sem);
                }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                else
                {
                    if ( MS_ITEM_CLOSED == hdi2ms_session_information ->ms_item_state )
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ITEM_PREPARED notified after item closed status =%d",status);
                    }
                    else
                    {
                        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                        hdi2ms_session_information->ms_item_state = state;
                        hdi2ms_session_information->ms_status = status;
                        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                        (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_TYPE_ROUTE_COMPLETED,NULL,0);
                    }
                }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                break;


            case MS_ITEM_ERROR:
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                if( (MS_XCON_TYPE_PLAY_USER_CONTENT == hdi2ms_session_information ->xconn_type
					|| MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD == hdi2ms_session_information ->xconn_type)
                    && ( MS_ITEM_CLOSED == hdi2ms_session_information ->ms_item_state ) )
                {
                     MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ITEM_PREPARED notified after item closed status =%d",status);
                }
            else if ( (MS_XCON_TYPE_PLAY_USER_CONTENT == hdi2ms_session_information ->xconn_type
				|| MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD == hdi2ms_session_information ->xconn_type)
                    && ( MS_ITEM_OPENED == hdi2ms_session_information ->ms_item_state ) )
            {
                  MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failure for the prepare item notified by MS status =%d",status);
                  LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                  hdi2ms_session_information->ms_item_state = state;
                  hdi2ms_session_information->ms_status = status;
                  UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
                else
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                {
                    LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef SHIM_LIVE_TO_NET_STREAMING
                    pre_ms_item_state = hdi2ms_session_information->ms_item_state;
#endif /* SHIM_LIVE_TO_NET_STREAMING */
                    hdi2ms_session_information->ms_item_state = state;
                    hdi2ms_session_information->ms_status = status;
                    UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                    if(status ==MS_STATUS_OK)   /*this may not be possible...we need find out*/
                    {
#ifdef METRO_IP_TUNING
                        PostIPLockUnlockEventToCore(xconnection, MS_StatusToString(status));
#endif
                    }

                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ITEM_ERROR status =%d",status);


                    if ( hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
                    {
                        int ret = OK;

                        switch ( status )
                        {
                            case MS_STATUS_FILE_READ_ERROR:
                            {
                                file_error_pld.error = READ_ERROR;
                            }
                            break;
                            case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
                            {
                                file_error_pld.error=SERVER_ACCESS_FORBIDDEN;
                            }
                            break;
                            case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
                            {
                                file_error_pld.error = SERVER_BUSY;
                            }
                            break;

                            case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
                            {
                                file_error_pld.error = SERVER_CONNECTION_ERROR;
                            }
                            break;
                            case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
                            {
                                file_error_pld.error = CLIENT_CONNECTION_LOST;
                            }
                            break;
                            case MS_STATUS_NETWORK_TIMED_OUT:
                            {
                                file_error_pld.error = NETWORK_READ_TIME_OUT;
                            }
                            break;
                            case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR :
                            {
                                file_error_pld.error = CLIENT_CONNECTION_FAILED;
                            }
                            break;
                            case MS_STATUS_MDI_ERROR:
                            {
                                file_error_pld.error = READ_ERROR;
                            }
                            break;
                            default:
                            {
                                ret = NOT_OK;
                            }
                        }

                        if ( OK == ret )
                        {
                            /*post to core*/
                            file_error_pld.xconnection = xconnection;

                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Posted ERROR status : %x file error:%d",status,file_error_pld.error);
                            osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                            if(osStatus != OS_NO_ERR)
                            {
                                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                            }
                        }
                        else
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Item error reported ms_status:%d",status);
                        }

                    }

#ifdef SHIM_TRANSCODING_FEATURE
                    if ( (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#ifdef SHIM_SYNC_AND_GO_FEATURE
                          ||(hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
                          ||(hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSFER_TO_NET)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
                          )
                    {
                        int ret = 0;

                        /*post to core*/
                        file_error_pld.xconnection = xconnection;
                        switch(status)
                        {
                           case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
                           {
                                 file_error_pld.error= NOT_FOUND;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND post error  NOT_FOUND to core, status : %x",status);
                           }
                              break;
                           case MS_STATUS_MDI_ERROR:
                           {
                                 file_error_pld.error=HDISHIM_NETWORK_MDI_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_MDI_ERROR post error  MDI_ERROR to core, status : %x",status);
                           }
                              break;
                          case MS_STATUS_DECODERS_ERROR:
                          case MS_STATUS_ES_FILTER_ERROR:
                          case MS_STATUS_DEMUX_INPUT_ERROR:
                          case MS_STATUS_DEMUX_OUTPUT_ERROR:
                          case MS_STATUS_DEMUX_REMUX_ERROR:
                          case MS_STATUS_OUTPUT_BUFFER_ERROR:
                          case MS_STATUS_MUX_ERROR:
                          case MS_STATUS_DRM_HW_ERROR:
                          {
                                 file_error_pld.error=HDISHIM_CDI_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDI error post error  CDI_ERROR to core, status : %x",status);
                          }
                           break;
                           default:
                           {
                              MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid MS status  status : %x",status);
                              ret = NOT_OK;
                           }
                        }

                        if ( ret == OK )
                        {
                           osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                           if(osStatus != OS_NO_ERR)
                           {
                               MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                           }
                        }
                    }
#endif /* SHIM_TRANSCODING_FEATURE */

#ifdef SHIM_LIVE_TO_NET_STREAMING
                    if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)
                    {
                        HDISHIM_PL_ERROR_XT error_payload;
                        BOOLEAN notify_error = FALSE;

                        error_payload.xconnection = xconnection;

                        switch(status)
                        {
                            case MS_STATUS_NETWORK_STREAMING_ERROR:
                            {
                                /* MS_STATUS_NETWORK_STREAMING_ERROR can only come for run request so not to signal semaphore */
                                signal_sem = FALSE;

                                /* Even if this error is coming and alreay SHIM cleared the RUN Called
                                 * flag(clearing this flag will happen only when stop and close calls
                                 * are made to MS) then not to notify this error to CORE.
                                 */
                                if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_RUN_CALLED)
                                {
                                    notify_error = TRUE;
                                    error_payload.error = HDISHIM_CLIENT_CONNECTION_FAILED;
                                }
                            }
                            break;

                            default:
                            {
                                /* For other errors if RUN called flag is set then it is the response for
                                 * RUN call, so not to signal the semaphore. */

                                /* This also can have problems but no options right now,
                                 * as MS is not telling ITEM ERROR is coming for which MS Call
                                 * Example below scenario:
                                 * 1) MS_RunItem Called (Without pending on Sem)
                                 * 2) Response for RUN Item Not Yet Came.
                                 * 3) MS_Stop Item Called (Pending On Sem)
                                 * 4) ITEM_ERROR is coming for the RUN Request.
                                 *    now we dont know for which request the ITEM Error is coming so the
                                 *    semaphore will be signaled as Run Called Flag is reset during
                                 *    MS_Stop Call.
                                 * 5) So SHIM returns STOP Failed to CORE.
                                 * 6) MS_STOPPED is coming for the STOP Request. Again Semaphore is signalled.
                                 * 7) CORE Calls Close.
                                 * 7) MS_Close is called.
                                 *    Pend Sem call will be called and it will come out immediatly as STOP
                                 *    signalled the semaphore previouly.
                                 * 8) So SHIM returns Close Failed to CORE.
                                 */
                                if(hdi2ms_session_information->shim_ms_item_flags & SHIM_MS_ITEM_RUN_CALLED)
                                {
                                    signal_sem = FALSE;
                                    notify_error = TRUE;
                                    error_payload.error = HDISHIM_CDI_ERROR;
                                }
                            }
                        }

                        if(notify_error == TRUE)
                        {
                            osStatus= OSQPostToCore(HDISHIM_EV_ERROR_XT, &error_payload, sizeof(error_payload));

                            if(osStatus != OS_NO_ERR)
                            {
                                MS_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "OSQPostToCore failed osStatus = %d", osStatus);
                            }
                        }
                    }
#endif /* SHIM_LIVE_TO_NET_STREAMING */


#ifdef SHIM_LIVE_TO_NET_STREAMING
                    if (signal_sem == TRUE)
#endif /* SHIM_LIVE_TO_NET_STREAMING */
                    {
                        MS_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "notify state[ERROR] =%d", state);
                        OSSemPost(hdi2ms_session_information->sync_sem);
                    }
#ifdef SHIM_LIVE_TO_NET_STREAMING
                    else
                    {
                        MS_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Not Signaling the Semaphore xconnection =%d", xconnection);
                    }
#endif /* SHIM_LIVE_TO_NET_STREAMING */
                }

#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
                if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                    || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                    || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
                         )
                {
                    if ( OK != SHIM_MSHandleErrorEvents(xconnection, status, state) )
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Handle Error Events failed");
                    }
                }
#endif/*#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK)*/
            break;

            case MS_ITEM_UNSOLICITED_ERROR:
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_ITEM_UNSOLICITED_ERROR async run time error ");

                /* This check is added for such scenario where though run item returns success but 
                 * it takes time for signalling semaphore and during that moment item_state gets 
                 * modified by unsolicited error if any fatal error triggers from MS.
                 *
                 * ======================
                 * Example below scenario:
                 * ======================
                 *   1)MS_RunItem Called (Pending On Sem)
                 *   2)Response for RUN Item Came and ms_item_state set as ITEM_RUNNING.
                 *   3)Semaphore is signalled for ITEM_RUNNING state by OSSemPost call.
                 *   4)Before coming out of pend semaphore call in Run Item, unsolicited error is triggered from MS.
                 *   5)Now, first item_state gets modified as ITEM_UNSOLICITED_ERROR from ITEM_RUNNING and then it
                 *     will come out from pend semaphore call in Run Item.
                 *   6)Due to this item_state modificaion because of delayed semaphore signalling, though Run item is 
                 *     successful but still it is treating as Run item is failed.
                 *
                 * ========
                 * Solution:
                 * ========
                 * Item state should not be modified in case of Run Item request until we get response for Run item call.
                 * Once item state is running successfully, only after that item state will be modified by next state (e.g.
                 * here ITEM_UNSOLICITED_ERROR).
                 *
                 * NOTE: As of now, we face this above mentioned issue only for copy protection failure, hence we handle only
                 * this type of fatal error(i.e. CDE:2) for play user content.
                 */
                if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT) &&
                    (status == MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR))
                {
                    if((hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED) &&
                        (hdi2ms_session_information->prev_ms_item_state == MS_ITEM_RUNNING))
                    {
                        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                        hdi2ms_session_information->ms_item_state = state;
                        hdi2ms_session_information->ms_status = status;
                        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                    }
                }
                else
                {
                    if((hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED))
                    {
                        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                        hdi2ms_session_information->ms_item_state = state;
                        hdi2ms_session_information->ms_status = status;
                        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                    }
                }
                /*a run time async error from MS... no need to pst the semaphore here */
                if (( hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LOCAL_RECORD)
#ifdef ENABLE_BDL_SUPPORT
                   || (MS_XCON_TYPE_LOCAL_BDL_RECORD == hdi2ms_session_information ->xconn_type)
#endif
                  )
                {
                    if(((status == MS_STATUS_DEMUX_OUTPUT_OVERFLOW) || (MS_STATUS_MDI_ERROR == status) || (MS_STATUS_RASP_OVERFLOW == status)) &&
                        (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED))
                    {

                        /*post to core*/
                        file_error_pld.xconnection = xconnection;
                        file_error_pld.error=WRITE_DELAY;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_DEMUX_OUTPUT_OVERFLOW or MS_STATUS_MDI_ERROR post error  WRITE_DELAY to core, status : %x",status);
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                    else if((status == MS_STATUS_NO_SPACE_ON_DISK) &&
                        (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED))
                    {

                        /*post to core*/
                        file_error_pld.xconnection = xconnection;
                        file_error_pld.error=RESOURCE_ERROR;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_NO_SPACE_ON_DISK post error  RESOURCE_ERROR to core, status : %x",status);
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                    else if((status == MS_STATUS_FILE_WRITE_ERROR) &&
                        (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED))
                    {

                        /*post to core*/
                        file_error_pld.xconnection = xconnection;
                        file_error_pld.error=WRITE_ERROR;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_FILE_WRITE_ERROR post error  WRITE_ERROR to core, status : %x",status);
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                    else if(status == MS_STATUS_FILE_READ_ERROR)
                    {
                        /* if possible post to core or
                           if required as a woraorung  SHIM to try to skip forward/backward to a position which is OK */
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_FILE_READ_ERROR");

                    }
#ifdef ENABLE_BDL_SUPPORT
                    else if ( hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LOCAL_BDL_RECORD)
                    {
                        if((status == MS_STATUS_REMUX_RESET) &&
                            (hdi2ms_session_information->ms_item_state != MS_ITEM_STOPPED))
                        {
                            remux_reset_pld.xconnection = xconnection;
                            /*post to core*/
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_REMUX_RESET post error  WRITE_ERROR to core, status : %x",status);
                            osStatus= OSQPostToCore(HDISHIM_EV_REMUX_RESET, &remux_reset_pld, sizeof(xconnection));
                            if(osStatus != OS_NO_ERR)
                            {
                                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                            }
                        }
                    }
#endif
#ifdef SHIM_PVR_WITH_DRM
                    else if (MS_STATUS_DRM_HW_ERROR == status)
                    {
                        /*Currently posting WRITE Error to Core. As we don't have fatal erroe specific to DRM*/
                    	file_error_pld.xconnection = xconnection;
                    	file_error_pld.error=WRITE_ERROR;
                    	MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_DRM_HW_ERROR post error  WRITE_ERROR to core, status : %x",status);
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
#endif
                    else
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Received status = %d Error handling is ignored now. Will be handled later as per the requirement if any",status);
                    }
                }
                else if ((hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LIVE_TO_NET)||
                         (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT)||
                         (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_PLAYBACK_TO_NETWORK)||
                         (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_PLAYBACK_TO_CD))
                {
                    HDISHIM_PL_ERROR_XT error_payload;
                    int retVal = OK;

                    error_payload.xconnection = xconnection;
                    switch(status)
                    {
                        case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
                        {
                            error_payload.error=HDISHIM_WRITE_DELAY;
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_DEMUX_OUTPUT_OVERFLOW post error WRITE_DELAY to core, status : %x",status);
                        }
                        break;

                        case MS_STATUS_NETWORK_SOCKET_ERROR:
                        case MS_STATUS_NETWORK_CONNECTION_LOST:
                        {
                            error_payload.error=HDISHIM_CLIENT_CONNECTION_LOST;
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_NETWORK_SOCKET_ERROR post error CLIENT_CONNECTION_LOST to core, status : %x",status);
                        }
                        break;

                        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
                        {
                            error_payload.error=HDISHIM_CLIENT_CONNECTION_LOST;
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_NETWORK_SOCKET_ERROR post error CLIENT_CONNECTION_LOST to core, status : %x",status);
                        }
                        break;

                        default:
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Received status = %d Error handling is ignored now. Will be handled later as per the requirement if any",status);
                            retVal = NOT_OK;
                        }
                    }

                    if (retVal == OK)
                    {
                        osStatus= OSQPostToCore(HDISHIM_EV_ERROR_XT, &error_payload, sizeof(error_payload));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                }

#ifdef SHIM_TRANSCODING_FEATURE
                    if ( (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#ifdef SHIM_SYNC_AND_GO_FEATURE
                          ||(hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSCODE_TO_DISK)
                          ||(hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSFER_TO_NET)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
                          )
                    {
                        int ret = OK;

                        file_error_pld.xconnection = xconnection;
                        switch(status)
                        {
                            case MS_STATUS_NETWORK_CONNECTION_LOST:
                            case MS_STATUS_DRM_AUTH_ERROR:
                            case MS_STATUS_ERROR:
                            case MS_STATUS_NETWORK_SOCKET_ERROR:
                           {
                               /*post to core*/
                               file_error_pld.error=CLIENT_CONNECTION_LOST;
                              MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_NETWORK_CONNECTION_LOST post error  CLIENT_CONNECTION_LOST to core, status : %x",status);
                           }
                           break;

                           case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Entered the if check MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED :%x",status);
                                file_error_pld.error=CLIENT_CONNECTION_LOST;
                           break;

                           case MS_STATUS_NETWORK_TIMED_OUT:
							   MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Entered the if check MS_STATUS_NETWORK_TIMED_OUT :%x",status);
									   file_error_pld.error = CLIENT_CONNECTION_LOST;
                           break;

                           case MS_STATUS_MDI_ERROR:
			       {
									file_error_pld.error=READ_ERROR;
									MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_MDI_ERROR post error  READ_ERROR to core, status : %x",status);


			       }
                                break;


                          case MS_STATUS_DECODERS_ERROR:
                          case MS_STATUS_ES_FILTER_ERROR:
                          case MS_STATUS_DEMUX_INPUT_ERROR:
                          case MS_STATUS_DEMUX_OUTPUT_ERROR:
                          case MS_STATUS_DEMUX_REMUX_ERROR:
                          case MS_STATUS_OUTPUT_BUFFER_ERROR:
                          case MS_STATUS_MUX_ERROR:
                          case MS_STATUS_DRM_HW_ERROR:
                          {
                                 file_error_pld.error=HDISHIM_CDI_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDI error post error  CDI_ERROR to core, status : %x",status);
                          }
                            break;
                          case MS_STATUS_FILE_READ_ERROR:
                          {
                                 file_error_pld.error=READ_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_FILE_READ_ERROR  post error READ_ERROR to core, status : %x",status);
                          }
                           break;
                           case MS_STATUS_FILE_WRITE_ERROR:
                           {
                                 file_error_pld.error=WRITE_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_FILE_WRITE_ERROR  post error WRITE_ERROR to core, status : %x",status);
                           }

                            break;
                           case MS_STATUS_FILE_ERROR:
                           {
                                 file_error_pld.error=HDISHIM_NETWORK_MDI_ERROR;
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_STATUS_FILE_ERROR post error  MDI_ERROR to core, status : %x",status);
							 }
                            break;
                            default:
                            {
                                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid MS status , status : %x",status);
                                 ret = NOT_OK;
                            }
                        }

                        if ( ret == OK )
                        {
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld, sizeof(file_error_pld));
                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                    }
#endif /* SHIM_TRANSCODING_FEATURE */



                if ( hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
                {
                    HDISHIM_PL_ERROR_XT xcon_error_pld;
                    ULONG event_type = HDI_EV_FILE_ERROR_XT; /* default to FILE_ERROR */
                    int ret = OK;

                    switch ( status )
                    {
                        case MS_STATUS_FILE_READ_ERROR:
                        {
                            file_error_pld.error = READ_ERROR;
                        }
                        break;
                        case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
                        {
                            file_error_pld.error=SERVER_ACCESS_FORBIDDEN;
                        }
                        break;
                        case MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED:
                        {
                            file_error_pld.error = SERVER_BUSY;
                        }
                        break;

                        case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
                        {
                            file_error_pld.error = SERVER_CONNECTION_ERROR;
                        }
                        break;
                        case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
                        {
                            file_error_pld.error = CLIENT_CONNECTION_LOST;
                        }
                        break;
                        case MS_STATUS_NETWORK_TIMED_OUT:
                        {
                            file_error_pld.error = NETWORK_READ_TIME_OUT;
                        }
                        break;
                        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR :
                        {
                            file_error_pld.error = CLIENT_CONNECTION_FAILED;
                        }
                        break;
                        case MS_STATUS_MDI_ERROR:
                        {
                            file_error_pld.error = READ_ERROR;
                        }
                        break;
#ifdef SHIM_PVR_WITH_DRM
                        /*Currently posting READ Error to Core. As we don't have fatal error specific to DRM*/
                        case MS_STATUS_DRM_HW_ERROR:
                        {
                        	file_error_pld.error = READ_ERROR;
                        }
                        break;
#endif
                        case MS_STATUS_DECODERS_ERROR:
                        case MS_STATUS_ES_FILTER_ERROR:
                        case MS_STATUS_DEMUX_INPUT_ERROR:
                        default:
                        {
                            ret = NOT_OK;
                        }
                        break;
                    }

                    if ( OK == ret )
                    {
                        /*post to core*/
                        file_error_pld.xconnection = xconnection;
                        MS_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Posting FILE_ERROR ms_status:%d error:%d",
                               status, file_error_pld.error);
                        osStatus= OSQPostToCore(HDI_EV_FILE_ERROR_XT, &file_error_pld,
                                                sizeof(file_error_pld));

                        if(osStatus != OS_NO_ERR)
                        {
                            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," OSQPostToCore failed osStatus = %d ",osStatus);
                        }
                    }
                    else
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid unsolicited error reported ms_status:%d",status);
                    }
                }

#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
                if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                     || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                     || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
                         )
                {
                    if ( OK != SHIM_MSHandleErrorEvents(xconnection, status, state) )
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Handle Error Events failed");
                    }
                }
#endif/*#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK)*/

                break;

            default:
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                hdi2ms_session_information->ms_item_state = state;
                hdi2ms_session_information->ms_status = status;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid state  for the state machine");
                break;
        }
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
    return;
}


#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
static void MS2HDINotifyPMTProcessingComplete(XCONNECTION xconnection, MS_STATUS status )
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"XConn = %d Status = %d ", xconnection, status);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_status = status;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if ( status != OK )
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS2HDINotifyPMTProcessingComplete failed");
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyPMTProcessingComplete Success");
        }

	MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[PMT Processing] =%d", hdi2ms_session_information->ms_item_state);
        OSSemPost(hdi2ms_session_information->sync_sem);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
    return;
}
#endif /* #if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) */


#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
/****************************************************************************
  FUNCTION         :   MS2HDINotifyUserContentComponents()
  DESCRIPTION   :   This API is called by the MS to pass the Component description data from
  the non TS stream
  INPUTS             :   XCONNECTION                                             xcon
                       MS_STATUS                                               status
                       const MS_USER_CONTENT_COMPONENTS        *p_components
  VALID RANGE   :   None
  OUTPUTS          :   None
  RETURNS          :   None
  Called By          :   MS
***************************************************************************/
static void MS2HDINotifyUserContentComponents(
                                    XCONNECTION                                             xcon,
                                        MS_STATUS                                               status,
                                        const MS_USER_CONTENT_COMPONENTS        *p_components)
{
    SHIM_PRIVATE_DATA     private_data = {0};
    HDI_STATUS hdi_status = OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Invalid params xcon:%d p_components:0x%x MS_Status:%d", xcon,p_components,status);
    if ((NULL != p_components) && (status == OK))
    {
        private_data.data_type = SHIM_PRIVATE_DATA_TYPE_USER_CONTENT;
        private_data.payload.comp_info.num_components = p_components ->num_components;
        if ( p_components ->num_components <= SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE )
        {
            memcpy(private_data.payload.comp_info.components,p_components ->components,p_components ->num_components);

            hdi_status = SHIM_CopyMSToSHIMUserCompInfo((SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *)private_data.payload.comp_info.components,(MS_USER_CONTENT_COMPONENT_DESCRIPTION    *)p_components ->components,p_components ->num_components);
            if ( OK == hdi_status )
            {
                hdi_status = CORETransferPrivateData(xcon, &private_data);

                if ( hdi_status != OK )
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORETransferPrivateData returned error:%d ",hdi_status);
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_CopyMSToSHIMUserCompInfo failed returned hdi_status:%d ",hdi_status);
            }
        }
        else
        {
            hdi_status = PARAMETER_ERROR;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid params  num_components:%d ",p_components ->num_components);
        }
    }
    else
    {
        hdi_status = PARAMETER_ERROR;
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid params xcon:%d p_components:0x%x MS_Status:%d", xcon,p_components,status);
    }
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdi_status:%d",hdi_status);
}

/****************************************************************************
  FUNCTION      : MS2HDIGetUserPreferredComponentPids()
  DESCRIPTION   : This API is called by the MS to read the user preferred ES Pids from core.
  INPUTS             :XCONNECTION                         xcon
                      MS_STATUS                           status
                      const MS_USER_CONTENT_COMPONENTS    *p_components
  VALID RANGE   : None
  OUTPUTS       : None
  RETURNS         None
  Called By     : MS
***************************************************************************/
static void MS2HDINotifyNewUCComponentStreams(XCONNECTION  xcon,
                                                MS_STATUS  status,
                                                const MS_USER_CONTENT_COMPONENTS  *p_components)
{
    HDI_STATUS                              hdi_status = OK;
    SHIM_USER_CONTENT_COMPONENTS            all_component_info;
    MS_DASH_SET_NEW_PERIOD_STREAM_PIDS      ms_pids_info = {0xFFFF,0xFFFF,0xFFFF};
    SHIM_USER_CONTENT_SELECTED_PIDS         selected_es_pids = {0xFFFF,0xFFFF,0xFFFF};

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Invalid params xcon:%d p_components:0x%x MS_Status:%d", xcon,p_components,status);
    if (p_components != NULL && (p_components ->num_components <= SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE))
    {

            all_component_info.num_components = p_components ->num_components;
            hdi_status = SHIM_CopyMSToSHIMUserCompInfo(all_component_info.components,p_components ->components,p_components ->num_components);

            if ( OK == hdi_status )
            {
                hdi_status = CORE_FindPreferredESPids(xcon, &all_component_info, &selected_es_pids);
                if ( hdi_status == OK )
                {
                    ms_pids_info.video_pid = selected_es_pids.video_pid;
                    ms_pids_info.audio_pid = selected_es_pids.audio_pid;
                    ms_pids_info.subtitle_pid = selected_es_pids.subtitle_pid;
                    MS_SetUCNewPeriodStreamPids(xcon, &ms_pids_info);
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORETransferPrivateData returned error:%d ",hdi_status);
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_CopyMSToSHIMUserCompInfo failed returned hdi_status:%d ",hdi_status);
            }
    }
    else
    {
        hdi_status = PARAMETER_ERROR;
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid params xcon:%d p_components:0x%x MS_Status:%d", xcon,p_components,status);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdi_status:%d",hdi_status);
}

#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

static void MS2HDINotifyItemEvent(XCONNECTION xconnection, const MS_ITEM_EVENT* pevent)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
	 HDI_STATUS        ErrStatus = OK;
	 SHIM_MS_STATUS ShimErrorStatus;
	 SHIM_IP_EVENT_DATA              Event_Data = { 0 };



    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d",xconnection);
    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);
    if (NULL == hdi2ms_session_information)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Params ",pevent->type);
        MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
        return;
    }
#if defined (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED)
    if ( NULL == hdi2ms_session_information ->ip_event_callback )
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Params ",pevent->type);
        MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
        return;
    }
#endif



    if(pevent != NULL)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Event %d received from MS for xConn %d !! ", pevent->type, xconnection);
        switch(pevent->type)
        {
#if defined (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED)
            case MS_ITEM_EVENT_NET_SRC_TIMED_OUT:
                if ((hdi2ms_session_information->xconn_type != MS_XCON_TYPE_LOCAL_PLAYBACK) &&
                 (hdi2ms_session_information->xconn_type!= MS_XCON_TYPE_LOCAL_RECORD))
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_VOD_EV_TIMEOUT,NULL,0);
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
                }
                break;
#endif
/*siva: Need to merge the below cases for underflow/recovered after confirmation from MS for common ms.h file*/
#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST) || defined(SHIM_PLAY_FROM_NETWORK_STREAMING)
    case MS_ITEM_EVENT_UNDERFLOW:
    {
        if ((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
                    ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
                    ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
                    ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
                    ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
                    ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
#ifdef SHIM_IP_UDP_MULTICAST
                    || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* defined(SHIM_IP_UDP_MULTICAST) */
                    )
        {
#ifdef SHIM_IP_UDP_MULTICAST
            if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
            {
                 int tuneshareIndex;
                 for(tuneshareIndex = 0; tuneshareIndex < MemoryFEDevice[hdi2ms_session_information->device_info.producer].num_shares; tuneshareIndex++)
                 {
                      if(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex] != XCONNECTION_INVALID)
                      (hdi2ms_session_information->ip_event_callback)(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex], SHIM_IP_ITEM_EVENT_UNDERFLOW,NULL,0);
                 }
            }
            else
#endif /* SHIM_IP_UDP_MULTICAST */
            {
                 (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_UNDERFLOW,NULL,0);
            }
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
        }
    }
        break;
    case MS_ITEM_EVENT_UNDERFLOW_RECOVERED:
    {
            if ((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
                        ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAY_USER_CONTENT)
                        ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD)
                        ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
                        ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
                        ||(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK))
            {
              (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED,NULL,0);
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
            }
    }
        break;
#endif /* #if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_PLAY_FROM_NETWORK_STREAMING)*/

#if defined(SHIM_PLAY_FROM_NETWORK_STREAMING)
    case MS_ITEM_EVENT_DECODER_STARVATION:
    {
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_STREAM_FROM_NETWORK)
        {
            (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_UNDERFLOW,NULL,0);
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
        }
    }
    break;
#endif /* #if defined(SHIM_PLAY_FROM_NETWORK_STREAMING) */

#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
            case MS_ITEM_EVENT_ABR_POSITION_EXPIRED:
            {
                if ( 0
#ifdef SHIM_IP_OTT_PLAYBACK
                     || (MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
                     || (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
#endif
                 )
                {
                  (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_ABR_POSITION_EXPIRED,NULL,0);
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
                }
            }
            break;
            case MS_ITEM_EVENT_ABR_DIAGNOSTIC:
            {
                SHIM_ABR_DIAGNOSTIC_INFO AbrDiagInfo = { 0 };
                int count, streamType=0;

                if ( 0
#ifdef SHIM_IP_OTT_PLAYBACK
                     || (MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
                     || (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                     || (MS_XCON_TYPE_PLAY_USER_CONTENT == hdi2ms_session_information->xconn_type)
#endif
                 )
                {
                    AbrDiagInfo .buffer_level_in_bytes = pevent ->data.abr_diagnostic_info.buffer_level_in_bytes;
                    AbrDiagInfo .observed_bitrate = pevent ->data.abr_diagnostic_info.observed_bitrate;
                    AbrDiagInfo .downloaded_chunk_no = pevent ->data.abr_diagnostic_info.downloaded_chunk_no;
                    AbrDiagInfo .decoded_chunk_no = pevent ->data.abr_diagnostic_info.decoded_chunk_no;
                    AbrDiagInfo .downloaded_chunk_size = pevent ->data.abr_diagnostic_info.downloaded_chunk_size;
                    AbrDiagInfo .decoded_chunk_size = pevent ->data.abr_diagnostic_info.decoded_chunk_size;
                    AbrDiagInfo .downloaded_chunk_bitrate = pevent ->data.abr_diagnostic_info.downloaded_chunk_bitrate;
                    AbrDiagInfo .decoded_chunk_bitrate = pevent ->data.abr_diagnostic_info.decoded_chunk_bitrate;
                    AbrDiagInfo .buffer_duration_in_milli = pevent ->data.abr_diagnostic_info.buffer_duration_in_milli;
                    AbrDiagInfo .actual_sub_channels_num = pevent ->data.abr_diagnostic_info.actual_sub_channels_num;

                    memcpy(
                            AbrDiagInfo .sub_chunnel_list_kbps,
                            pevent ->data.abr_diagnostic_info.sub_chunnel_list_kbps,
                            sizeof ( AbrDiagInfo .sub_chunnel_list_kbps ));

                    AbrDiagInfo .abr_asset_type = pevent ->data.abr_diagnostic_info.abr_asset_type;
                    AbrDiagInfo .playlist_elapsed_time = pevent ->data.abr_diagnostic_info.playlist_elapsed_time;
                    AbrDiagInfo .playlist_publish_time = pevent ->data.abr_diagnostic_info.playlist_publish_time;

                    for(streamType = 0; streamType < SHIM_MAX_ABR_STREAM_TYPE; streamType++)
                    {
                        AbrDiagInfo .download_elapsed_time[streamType] = pevent ->data.abr_diagnostic_info.download_elapsed_time[streamType];
                        AbrDiagInfo .segment_ranges[streamType].start = pevent ->data.abr_diagnostic_info.segment_ranges[streamType].start;
                        AbrDiagInfo .segment_ranges[streamType].end = pevent ->data.abr_diagnostic_info.segment_ranges[streamType].end;
                        AbrDiagInfo .segment_ranges[streamType].valid = pevent ->data.abr_diagnostic_info.segment_ranges[streamType].valid;
                    }

                                /*Printing the diagnostic values*/
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .buffer_level_in_bytes:%d AbrDiagInfo .observed_bitrate:%d AbrDiagInfo .downloaded_chunk_no:%d",
                    AbrDiagInfo .buffer_level_in_bytes,
                    AbrDiagInfo .observed_bitrate,
                    AbrDiagInfo .downloaded_chunk_no );


                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .decoded_chunk_no:%d AbrDiagInfo .downloaded_chunk_size:%d AbrDiagInfo .decoded_chunk_size:%d AbrDiagInfo .downloaded_chunk_bitrate:%d",
                                AbrDiagInfo .decoded_chunk_no,
                                AbrDiagInfo .downloaded_chunk_size,
                                AbrDiagInfo .decoded_chunk_size,
                                AbrDiagInfo .downloaded_chunk_bitrate );

                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .decoded_chunk_bitrate:%d AbrDiagInfo .buffer_duration_in_milli:%d AbrDiagInfo .actual_sub_channels_num:%d",
                                AbrDiagInfo .decoded_chunk_bitrate,
                                AbrDiagInfo .buffer_duration_in_milli,
                                AbrDiagInfo .actual_sub_channels_num);

                    for ( count = 0;count <AbrDiagInfo .actual_sub_channels_num; ++count  )
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .sub_chunnel_list_kbps[%d]:%d",count,AbrDiagInfo .sub_chunnel_list_kbps[count]);
                    }

                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .abr_asset_type:%d AbrDiagInfo .playlist_elapsed_time:%lu AbrDiagInfo .playlist_publish_time:%lu",
                                AbrDiagInfo .abr_asset_type,
                                AbrDiagInfo .playlist_elapsed_time,
                                AbrDiagInfo .playlist_publish_time );

                    for(streamType = 0; streamType < SHIM_MAX_ABR_STREAM_TYPE; streamType++)
                    {
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AbrDiagInfo .download_elapsed_time[%d]:%lu   AbrDiagInfo .segment_ranges[%d].valid:%d   AbrDiagInfo .segment_ranges[%d].start:%lu   AbrDiagInfo .segment_ranges[%d].end:%lu",
                            streamType, AbrDiagInfo .download_elapsed_time[streamType],
                            streamType, AbrDiagInfo .segment_ranges[streamType].valid,
                            streamType, AbrDiagInfo .segment_ranges[streamType].start,
                            streamType, AbrDiagInfo .segment_ranges[streamType].end);
                    }

                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC,&AbrDiagInfo,sizeof(AbrDiagInfo));
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
                }
            }
            break;
#endif /* #ifdef    SHIM_IP_OTT_PLAYBACK*/

            case MS_ITEM_EVENT_ABR_ASSET_INFO:
            {
                if ( FALSE
#ifdef SHIM_IP_ABR_CONTENT_DURATION
                     || (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
#endif
#ifdef ENABLE_MPEG_DASH
                     || (MS_XCON_TYPE_PLAY_USER_CONTENT == hdi2ms_session_information->xconn_type)
#endif
                 )
                 {
                    MS2HDINotifyDuration(xconnection,pevent ->data.abr_asset_info.asset_duration_ms,0);
                 }
                 else
                 {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
                 }
            }
            break;
            case MS_ITEM_EVENT_FRAME_PRESENTED:
            {
                if ( FALSE
#ifdef ENABLE_MPEG_DASH
                     || (MS_XCON_TYPE_PLAY_USER_CONTENT == hdi2ms_session_information->xconn_type)
#endif
                    )
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_ITEM_EVENT_FRAME_PRESENTED,NULL,0);
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d!!", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
                }
             }
           break;

#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
            case MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE:
            if ( FALSE
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
                || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER)
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                || (hdi2ms_session_information->xconn_type ==MS_XCON_TYPE_UDP_CLIENT)
#endif /* defined(SHIM_IP_UDP_VOD_PLAYBACK) */
#ifdef SHIM_IP_UDP_MULTICAST
                || (hdi2ms_session_information->xconn_type ==MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* defined(SHIM_IP_UDP_MULTICAST) */
                )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_IP_EVENT_LOCKED  received from MS for xConn %d for xcon type : %d !! ", xconnection,hdi2ms_session_information->xconn_type);

#ifdef SHIM_IP_UDP_MULTICAST
                if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
                {
                     int tuneshareIndex;
                     for(tuneshareIndex = 0; tuneshareIndex < MemoryFEDevice[hdi2ms_session_information->device_info.producer].num_shares; tuneshareIndex++)
                     {
                          if(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex] != XCONNECTION_INVALID)
                          (hdi2ms_session_information->ip_event_callback)(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex], SHIM_IP_EVENT_LOCKED,NULL,0);
                     }

                }
                else
#endif /* SHIM_IP_UDP_MULTICAST */
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_LOCKED,NULL,0);
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
            }
            break;
#endif /* defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) */


            case   MS_ITEM_EVENT_SIGNAL_UNLOCKED:
            case   MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE:
            {
            if(
			(MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type) ||
			(MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
             	)
            {
                ErrStatus = SHIM_MSConvertMSErrorCodes(pevent ->data.signal_unlocked_info.reason, &ShimErrorStatus);
                if ( ErrStatus != OK )
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect MS error code:%d recieved for event type:%d",pevent ->data.signal_unlocked_info.reason,pevent ->type);
                }
                else
                {
                    Event_Data.shim_ms_status = ShimErrorStatus;
                }

                if ( pevent->type == MS_ITEM_EVENT_SIGNAL_UNLOCKED )
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_UNLOCKED,&Event_Data,sizeof(SHIM_IP_EVENT_DATA));
                }

		else if ( pevent->type == MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE )
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE,&Event_Data,sizeof(SHIM_IP_EVENT_DATA));
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
            }
        }
        break;
	case   MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	{
		if(
			(MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type) ||
			(MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type) ||
			(MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD== hdi2ms_session_information->xconn_type)
             	)
            {
                ErrStatus = SHIM_MSConvertMSErrorCodes(pevent ->data.signal_unlocked_info.reason, &ShimErrorStatus);
                if ( ErrStatus != OK )
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect MS error code:%d recieved for event type:%d",pevent ->data.signal_unlocked_info.reason,pevent ->type);
                }
                else
                {
                    Event_Data.shim_ms_status = ShimErrorStatus;
                }

                if ( pevent->type == MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE )
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE,&Event_Data,sizeof(SHIM_IP_EVENT_DATA));
                }

            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
            }
	}

	break;
        case    MS_ITEM_EVENT_SIGNAL_LOCKED:
        {
            if (
                 (MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type) ||
                 (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
	         )
            {
                (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_LOCKED,NULL,0);
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Incorrect Event %d received from MS for xConn %d for xcon type : %d !! ", pevent->type, xconnection,hdi2ms_session_information->xconn_type);
            }
        }
        break;

        case MS_ITEM_EVENT_ABR_NETWORK_ERROR:
        case MS_ITEM_EVENT_ABR_DISK_ERROR:
        case MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR:
        {
            /* Propagate the network/disk errors to Application */
            SHIM_ABR_ERROR_STATUS_INFO shim_abr_error_status = {0};
            SHIM_IP_EVENT_TYPE event = SHIM_IP_EVENT_TYPE_INVALID;
            switch(pevent->type)
            {
                case MS_ITEM_EVENT_ABR_NETWORK_ERROR:
                    event = SHIM_IP_ITEM_EVENT_ABR_NETWORK_ERROR;
                    break;
                case MS_ITEM_EVENT_ABR_DISK_ERROR:
                    event = SHIM_IP_ITEM_EVENT_ABR_DISK_ERROR;
                break;
                case MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR:
                    event = SHIM_IP_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR;
                break;
            }
            SHIM_MSConvertMSErrorCodes(pevent->data.abr_error_status_info.ms_status, &shim_abr_error_status.shim_error_status);
            shim_abr_error_status.error_code = (uint32_t*)pevent->data.abr_error_status_info.error_code;
            (hdi2ms_session_information->ip_event_callback)(xconnection, event,&shim_abr_error_status,sizeof(SHIM_ABR_ERROR_STATUS_INFO));
        }
        break;

        case MS_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED:
        {
            /* Propagate the vidoe profile changed notification to Application */
            SHIM_VIDEO_PROFILE_CHANGED_INFO shim_video_profile_changed = {0};
            SHIM_IP_EVENT_TYPE event = SHIM_IP_EVENT_TYPE_DASH_VIDEO_PROFILE_CHANGED;
            shim_video_profile_changed.horizontal_res = (unsigned int)pevent->data.video_profile_info.horizontal_res;
            shim_video_profile_changed.vertical_res = (unsigned int)pevent->data.video_profile_info.vertical_res;
            shim_video_profile_changed.bitrate = (unsigned long)pevent->data.video_profile_info.bitrate;
            shim_video_profile_changed.is_interlaced = (BOOLEAN) pevent->data.video_profile_info.is_interlaced;

            (hdi2ms_session_information->ip_event_callback)(xconnection, event,&shim_video_profile_changed,sizeof(SHIM_VIDEO_PROFILE_CHANGED_INFO));
        }
        break;

        default:
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS2HDINotifyItemEvent: Invalid event  type = %d",pevent->type);
           break;

        }
    }
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
    return;
}

static void MS2HDINotifyXconnInfo(XCONNECTION xconnection,
                                  MS_STATUS status,
                                  XLONG packet_size)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d Status = %d, Packet_size = %ld",xconnection,status,packet_size);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);



    if(hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        hdi2ms_session_information->packet_size = packet_size;
        hdi2ms_session_information->ms_status = status;
        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d PacketSize = %d Status = %d !! ", xconnection, packet_size, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}


static void MS2HDINotifyPrivateData(XCONNECTION xconnection,
                                    XLONG ref_high,
                                    XULONG ref_low,
                                    int size,
                                    const void *data)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    XI64 new_pmt_packet_number;
    BOOLEAN spurious_pmt = FALSE;


    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, High = %d, Low = %d, size = %d", xconnection,
                                                        ref_high, ref_low, size);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);



    if(hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        XI64SetLong(&new_pmt_packet_number, ref_high, ref_low);

        /* Rewind so previous packet number should be greater than new one */
        if (((hdi2ms_session_information->play_speed < 0) &&
        (XI64GE(&hdi2ms_session_information->pmt_packet_number, &new_pmt_packet_number) == XFALSE)) ||

        /* FF so new packet number should be greater than previous one */
        ((hdi2ms_session_information->play_speed > 0) &&
        (XI64GE(&new_pmt_packet_number, &hdi2ms_session_information->pmt_packet_number) == XFALSE))
        )
        {
            spurious_pmt = TRUE;
        }
        else /* PMT is not spurious so update packet number */
        {
            spurious_pmt = FALSE;
            hdi2ms_session_information->pmt_packet_number = new_pmt_packet_number;
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }



    if (spurious_pmt == FALSE)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d PMT received from MS & notified to CORE !! ", xconnection);
        COREPmtTransferXt(xconnection, (USHORT)size, (UBYTE *)data);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
static void MS2HDINotifyPrivateDataEx(XCONNECTION xcon,MS_PRIVATE_DATA *p_private_data)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    SHIM_PRIVATE_DATA     private_data = { 0 };
#ifdef DEBUG_PMT_DATA
    int i = 0;
#endif /*DEBUG_PMT_DATA*/

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d p_private_data: 0x%x", xcon,
                                                        p_private_data);

    if ( NULL == p_private_data )
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS_PRIVATE_DATA is NULL");
        return;
    }
    /*copying the data from MS to SHIM data structure*/

    switch ( p_private_data ->data_type )
    {
        case  MS_PRIVATE_DATA_TYPE_PMT:
        {
            private_data.data_type =  SHIM_PRIVATE_DATA_TYPE_PMT;
            private_data.payload.pmt_info.packet_number = p_private_data ->payload.pmt_info.packet_number;
            private_data.payload.pmt_info.actual_pmt_size = p_private_data ->payload.pmt_info.actual_pmt_size;

            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM: PMT Info is recieved");

            if ( p_private_data ->payload.pmt_info.actual_pmt_size > SHIM_MAX_PMT_SIZE )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"\nactual_pmt_size: %d is more than max pmt size",p_private_data ->payload.pmt_info.actual_pmt_size);
                return;
            }
            memcpy(private_data.payload.pmt_info.pmt,p_private_data ->payload.pmt_info.pmt,p_private_data ->payload.pmt_info.actual_pmt_size);

#ifdef DEBUG_PMT_DATA
            for ( i =0; i <private_data.payload.pmt_info.actual_pmt_size; ++i )
            {
                printf("%x ",private_data.payload.pmt_info.pmt[i]);

                if ( (i % 19)==0 )
                {
                    printf("\n");
                }
            }
            printf("\n[END]\n");
#endif /* DEBUG_PMT_DATA */
        }
        break;
        case MS_PRIVATE_DATA_TYPE_ECM:
        {
            private_data .data_type = SHIM_PRIVATE_DATA_TYPE_ECM;
            private_data .payload.ecm_info.packet_number = p_private_data ->payload.ecm_info.packet_number;
            private_data .payload.ecm_info.num_packets  = p_private_data ->payload.ecm_info.num_packets;
            private_data .payload.ecm_info.actual_ecm_size = p_private_data ->payload.ecm_info.actual_ecm_size;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM: ECM Info is recieved");

            if ( p_private_data ->payload.ecm_info.actual_ecm_size > SHIM_MAX_ECM_SIZE )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"\nactual_ecm_size: %d is more than max ecm size",p_private_data ->payload.ecm_info.actual_ecm_size);
                return;
            }

            memcpy(private_data .payload.ecm_info.ecm_block,p_private_data ->payload.ecm_info.ecm_block,p_private_data ->payload.ecm_info.actual_ecm_size);



#ifdef DEBUG_ECM_DATA
            for ( i =0; i <private_data.payload.ecm_info.actual_ecm_size; ++i )
            {
                printf("%x ",private_data.payload.ecm_info.ecm_block[i]);

                if ( (i % 19)==0 )
                {
                    printf("\n");
                }
            }
            printf("\n[END]\n");
#endif /* DEBUG_ECM_DATA */
        }
        break;
        default:
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid data type :%d received \r\n",p_private_data ->data_type);
            break;
    }

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xcon);

    if(hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        /*Passing private data as it is from MS*/
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Before calling the CORETransferPrivateData");
        CORETransferPrivateData(xcon, &private_data);
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"After calling the CORETransferPrivateData");

       UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xcon);
    }
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"VOID");
}
#endif /* SHIM_IP_OTT_PLAYBACK || SHIM_IP_OTT_VOD_PLAYBACK */

static void MS2HDINotifyPosition(XCONNECTION xconnection,
                                 XBOOL is_set,
                                 MS_STATUS status,
                                 XULONG new_position)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
    SHIM_IP_NW_PB_POSITION pbposition = { 0 };
    SHIM_MS_STATUS ShimError = SHIM_MS_STATUS_OK;
#endif

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d IsSet = %d, Status = %d, NewPosition = %d",
                        xconnection,is_set,status,new_position);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_status = status;
        hdi2ms_session_information->play_position = new_position;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
        if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
             )
        {
            if ( is_set == TRUE )
            {
                pbposition.position = new_position;
                pbposition.xconnection = xconnection;
                SHIM_MSConvertMSErrorCodes(status, &ShimError);

                pbposition .position_status = ShimError;
                (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_TYPE_SET_POSITION, &pbposition, sizeof(pbposition));
            }
            else
            {
               /*For Get Position alone async is not needed as of now*/
                OSSemPost(hdi2ms_session_information->sync_sem_Posit);
            }
        }
        else
#endif/*SHIM_HTTP_ASYNC_INTERFACE_HANDLING*/
        {
            /* This is a response to a SetPosition() */
            OSSemPost(hdi2ms_session_information->sync_sem_Posit);
        }


        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d New position %u notified, is_set = %d, Status = %d!! ", xconnection, new_position, is_set, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}


static void MS2HDINotifyDashSegTime(XCONNECTION xconnection,
                                 MS_DASH_SEGMENT_TIMELINE segment_timeline)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d ", xconnection);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->dash_seg_timeline = segment_timeline;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* This is a response to a GetSegTimeline() */
        OSSemPost(hdi2ms_session_information->sync_sem_dash);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"xConnection %d  pts:0x%llx starttime:%llu", xconnection, segment_timeline.segment_pts,segment_timeline.segment_starttime);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

static void MS2HDINotifyDiagnosticInfo(XCONNECTION xconnection,
                                 MS_DIAGNOSTICS_INFO ms_diag_info)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d ", xconnection);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_diag_info = ms_diag_info;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* This is a response to a GetMSDiagnostics() */
        OSSemPost(hdi2ms_session_information->sync_sem_diag);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"xConnection %d  video_buffer(size/usage): %u/%u", xconnection, ms_diag_info.video_buffer_size, ms_diag_info.video_buffer_used);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

static void MS2HDINotifySignedPlayPosition(XCONNECTION xconnection,
                                 XBOOL is_set, MS_STATUS status, XLONG new_position)
{
        SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
        SHIM_IP_NW_PB_POSITION pbposition = { 0 };
        SHIM_MS_STATUS ShimError = SHIM_MS_STATUS_OK;
#endif

        MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d IsSet = %d, Status = %d, NewPosition = %d",
                            xconnection,is_set,status,new_position);

        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if (hdi2ms_session_information != NULL)
        {
            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

            hdi2ms_session_information->ms_status = status;
            hdi2ms_session_information->position = new_position;

            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
            if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
                 )
            {
                if ( is_set == TRUE )
                {
                    pbposition.position = new_position;
                    pbposition.xconnection = xconnection;
                    SHIM_MSConvertMSErrorCodes(status, &ShimError);

                    pbposition .position_status = ShimError;
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_TYPE_SET_POSITION, &pbposition, sizeof(pbposition));
                }
                else
                {
                   /*For Get Position alone async is not needed as of now*/
                    OSSemPost(hdi2ms_session_information->sync_sem_Posit);
                }
            }
            else
#endif/*SHIM_HTTP_ASYNC_INTERFACE_HANDLING*/
            {
                OSSemPost(hdi2ms_session_information->sync_sem_Posit);
            }


            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d New position %u notified, is_set = %d, Status = %d!! ", xconnection, new_position, is_set, status);
        }
        else
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
        }

        MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");

}


#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
static void MS2HDINotifyDuration(XCONNECTION      xcon,
                                            XULONG           duration,
                                           MS_STATUS        status)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    SHIM_IP_NW_DURATION        nwduration = { 0 };
    SHIM_MS_STATUS ShimError = SHIM_MS_STATUS_OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d duration = %u status :%d",
                        xcon,duration,status);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xcon);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_status = status;
        hdi2ms_session_information->play_duration = duration;
        hdi2ms_session_information->bIsdurationreq = FALSE;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        SHIM_MSConvertMSErrorCodes(status, &ShimError);
        nwduration.xconnection = xcon;
        nwduration.duration    = duration;
        nwduration.duration_status =  ShimError;

        (hdi2ms_session_information->ip_event_callback)(xcon, SHIM_IP_EVENT_TYPE_DURATION, &nwduration, sizeof(nwduration));

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d duration %u  Status = %d!! ", xcon, duration, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xcon);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || SHIM_IP_OTT_VOD_PLAYBACK */

static void MS2HDINotifySpeed(XCONNECTION xconnection,
                              XBOOL is_set,
                              MS_STATUS status,
                              XLONG speed)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
    SHIM_IP_NW_PB_SET_SPEED stSetSpeed = { 0 };
    SHIM_MS_STATUS ShimError = SHIM_MS_STATUS_OK;
#endif
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, IsSet = %d, Status = %d, Speed = %d",
                                        xconnection, is_set, status, speed);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);


    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_status = status;
        hdi2ms_session_information->play_speed = speed;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        if((XBOOL)TRUE == is_set)
        {
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
            if ((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
            )
            {
                stSetSpeed.xconnection  = xconnection;
                stSetSpeed.speed = speed;
                SHIM_MSConvertMSErrorCodes(status, &ShimError);
                stSetSpeed.set_speed_status = ShimError;

                (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_TYPE_SET_SPEED, &stSetSpeed, sizeof(SHIM_IP_NW_PB_SET_SPEED));
            }
            else
#endif /* SHIM_HTTP_ASYNC_INTERFACE_HANDLING */
            {
                OSSemPost(hdi2ms_session_information->sync_sem_Speed);
            }
        }

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d New speed %u is_set = %d notified Status = %d!! ", xconnection, speed, is_set, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

static void MS2HDINotifyEOF(XCONNECTION xconnection, XBOOL is_eof)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    BOOLEAN                                  bStopVideo = TRUE,bStopAudio = TRUE;
    int count;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, Eof = %d\n", xconnection, is_eof);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        /* Translate MS EOF into HDI EOF & Playback Position */
        if (is_eof == XTRUE)
        {
            hdi2ms_session_information->flags |= SHIM_MS2HDI_FLAGS_EOF;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"EOF reached for xConnection %d !! ", xconnection);
        }
        else
        {
            hdi2ms_session_information->flags |= SHIM_MS2HDI_FLAGS_BOF;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"BOF reached for xConnection %d !! ", xconnection);
        }

               /*Check for the transcoding transfer status, and return*/
			  /* It's time to notify the core since EOF or BOF has been reached */
			 if (hdi2ms_session_information ->xconn_type == MS_XCON_TYPE_TRANSFER_TO_NET)
			 {
			     HDI_PL_FILE_ERROR_XT eof_pld;

		            /* Translate MS EOF into HDI EOF & Playback Position */
		            if( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_EOF )
		            {
		                eof_pld.error = FILE_EOF;
		                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyControlComponent: EOF reached for xConnection %d !! ", xconnection);
		            }
		            else /* It is BOF Notification. */
		            {
		                eof_pld.error = FILE_START_OF_FILE;
		                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyControlComponent: BOF reached for xConnection %d !! ", xconnection);
		            }
		            /* Post event to CORE */
		            //          hdi2ms_session_information->ms_item_state=MS_ITEM_STOPPED;
		            hdi2ms_session_information->flags = 0;
		            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
		            eof_pld.xconnection = xconnection;
		            OSQPostToCore(HDI_EV_FILE_ERROR_XT, &eof_pld, sizeof(eof_pld));
		            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notified core about the File status..........!");

		            MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");

			     return;

	 }

        for ( count = 0; count < SHIM_HDI2MS_INVALID_COMPONENT; ++count )
        {
            switch ( count )
            {
                case SHIM_HDI2MS_VIDEO:
                {
                      if (  SHIM_HDI2MS_COMPONENT_STATE_DISABLE == hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].TransState )
                      {
                        bStopVideo = FALSE;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Not stopping the video decoder since the transition is happening");
                      }
                }
                 break;
                case SHIM_HDI2MS_AUDIO:
                {
                      if (  SHIM_HDI2MS_COMPONENT_STATE_DISABLE == hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].TransState )
                      {
                        bStopAudio = FALSE;
                        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Not stopping the audio decoder since the transition is happening");
                      }
                }
                  break;
            }
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        /* It is required to clsoe the decoders and send the notification to the core
          Both in case of EOF and BOF notification. */

        if ( TRUE == bStopAudio )
        {
              MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Stopping Audio decoder for Xconn = %d, bIsSHIMStoppedDecoders :%d ", xconnection,hdi2ms_session_information->bIsSHIMStoppedDecoders);
              /* It is required to stop Audio decoder and send the decoder stop notification to the core. */
              if(playBackStopAudioDecoderXt(xconnection) != OK)
              {
                  MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS2HDINotifyEOF: Not able to stop Audio decoder");
              }
              else/* Audio decoder is stoped successfully */
              {
                  MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyEOF: Audio decoder stoped successfully");
              }
        }

         if ( TRUE == bStopVideo )
         {
           MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Stopping Video decoder for Xconn = %d, bIsSHIMStoppedDecoders :%d ", xconnection,hdi2ms_session_information->bIsSHIMStoppedDecoders);
           if(playBackStopVideoDecoderXt(xconnection) != OK)
           {
               MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MS2HDINotifyEOF: Not able to stop video decoder");
           }
           else/* Video decoder is stoped successfully */
           {
               MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyEOF: Video decoder stoped successfully");
           }
        }

        hdi2ms_session_information->bIsSHIMStoppedDecoders=TRUE;
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Stopped decoders for Xconn = %d, bIsSHIMStoppedDecoders :%d ", xconnection, hdi2ms_session_information->bIsSHIMStoppedDecoders);

#ifdef IP_VOD_SUPPORTED
        if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_CLIENT_VOD)
        {
            /* streaming of data is stopped and EOF reached from MS*/
            if(is_eof == XTRUE && hdi2ms_session_information->streaming_ended== TRUE)
            {
                (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_VOD_EV_EOF, NULL, 0);
            }
            else
            {
                /* streaming of data is stopped and BOF reached from MS*/
                if(is_eof == XFALSE && hdi2ms_session_information->streaming_ended == TRUE)
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_VOD_EV_BOF, NULL, 0);
                }
            }
        }
#endif

#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
        if((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
          || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
          || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
            )
        {
            /* streaming of data is stopped and EOF reached from MS*/
            if(is_eof == XTRUE)
            {
                /* SGM: Revisit the events to be posted to the CORE in case of DLNA */
                (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_VOD_EV_EOF, NULL, 0);
            }
            else
            {
                /* streaming of data is stopped and BOF reached from MS*/
                if(is_eof == XFALSE)
                {
                    (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_VOD_EV_BOF, NULL, 0);
                }
            }
        }
#endif/*#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)*/

    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

/*******************************************************************************
 *
 *  Function Name : MS2HDINotifyFramesAdvanced
 *  Description   : Callback from Media Streamer for MS_AdvanceFrames.
 *
 *  Parameters    : xconn
 *                  status
 *  Changes       : Nothing
 *  Returns       : void
 *
 ******************************************************************************/
static void MS2HDINotifyFramesAdvanced(XCONNECTION xconnection, MS_STATUS status)
{
    /* Not being used currently */
}

static void MS2HDINotifyControlComponent(XCONNECTION xconnection,
                                         XBOOL is_enabled,
                                         MS_COMPONENT_TYPE component,
                                         MS_STATUS status)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_PL_FILE_ERROR_XT eof_pld;
    SHIM_HDI2MS_STATE      compstate = SHIM_HDI2MS_COMPONENT_STATE_DISABLE;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, IsEnabled = %d, Component = %d, Status = %d",
    xconnection,is_enabled,component,status);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if ( XTRUE == is_enabled )
    {
      compstate = SHIM_HDI2MS_COMPONENT_STATE_ENABLED;
    }

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        hdi2ms_session_information->ms_status = status;

    switch( component  )
     {
         case MS_COMPONENT_VIDEO:
         {
             if ( OK == status  )
             {
             hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].CurrState = compstate;
             }
             hdi2ms_session_information ->compinfo[SHIM_HDI2MS_VIDEO].TransState = SHIM_HDI2MS_COMPONENT_STATE_INVALID;
         }
         break;
         case MS_COMPONENT_AUDIO:
         {
             if ( OK == status  )
             {
             hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].CurrState = compstate;
             }
             hdi2ms_session_information ->compinfo[SHIM_HDI2MS_AUDIO].TransState = SHIM_HDI2MS_COMPONENT_STATE_INVALID;
         }
         break;
         default:
         {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid component at Notified  is_enabled:%d  component:%d",is_enabled,component);
         }
     }


        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

     /*In Some corner scenario this was needed where both control comp via the CORE is called and also via the SHIM is called so for CORE alone the sync sem should
      * be posted and for SHIM call it should not be posted.
      */
      if ( hdi2ms_session_information ->sync_sem_count > 0 )
      {
	MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[control comp] =%d", hdi2ms_session_information->ms_item_state);
         OSSemPost(hdi2ms_session_information->sync_sem);
         /*Note sync sem count is used for control component only as of now*/
         --hdi2ms_session_information ->sync_sem_count;
         MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d sync_sem_count:%d!! ", xconnection, hdi2ms_session_information ->sync_sem_count);
      }
    /* This is just to handle the case of EOF/BOF in which case we
    stop the decoder. as core expects that. and notify them. */
    if(( ( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_EOF ) ||
        ( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_BOF ) )
        && ( hdi2ms_session_information->EOF_BOF_NotifiedToCore > 0 ))
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyControlComponent - Not posting Sem Since it is EOF/BOF special case!!!");

            LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            hdi2ms_session_information->EOF_BOF_NotifiedToCore--;


            /* It's time to notify the core since EOF or BOF has been reached */
            if(hdi2ms_session_information->EOF_BOF_NotifiedToCore == 0)
            {
                /* Translate MS EOF into HDI EOF & Playback Position */
                if( hdi2ms_session_information->flags & SHIM_MS2HDI_FLAGS_EOF )
                {
                    eof_pld.error = FILE_EOF;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyControlComponent: EOF reached for xConnection %d !! ", xconnection);
                }
                else /* It is BOF Notification. */
                {
                    eof_pld.error = FILE_START_OF_FILE;
                    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MS2HDINotifyControlComponent: BOF reached for xConnection %d !! ", xconnection);
                }
                /* Post event to CORE */
                //          hdi2ms_session_information->ms_item_state=MS_ITEM_STOPPED;
                hdi2ms_session_information->flags = 0;
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                eof_pld.xconnection = xconnection;
                OSQPostToCore(HDI_EV_FILE_ERROR_XT, &eof_pld, sizeof(eof_pld));
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Notified core about the File status..........!");
            }
            else
            {
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
        }
        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d ControlComponent Notification arrived Status = %d!! ", xconnection, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

#ifdef SHIM_IP_UDP_MULTICAST
void MS2HDINotifyUpdateMulticastAddress(XCONNECTION xcon, MS_STATUS status,
                                     MS_MULTICAST_ACTION requested_action,
                                     MS_MULTICAST_ADDR*    requested_addr_array,
                                     unsigned int  requested_array_size,
                                     unsigned short port)
{

    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, Action = %d, Status = %d",
                                                    xcon, requested_action, status);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xcon);

    if (hdi2ms_session_information != NULL)
    {
         LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        hdi2ms_session_information->ms_status = status;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

	MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[UDP multicast] =%d", hdi2ms_session_information->ms_item_state);
        OSSemPost(hdi2ms_session_information->sync_sem);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xcon %d UpdateMulticastAddress Notification arrived Status = %d!! ", xcon, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xcon);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");

}
#endif
static void MS2HDINotifyConfigComponent(XCONNECTION xconnection,
                                        MS_COMPONENT_CONFIG_OPERATION operation,
                                        MS_COMPONENT_TYPE component,
                                        MS_STATUS status)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Xconnection = %d, Operation = %d, Component = %d, Status = %d",
                                                    xconnection, operation, component, status);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if (hdi2ms_session_information != NULL)
    {
        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        hdi2ms_session_information->ms_status = status;

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

	MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"notify state[config comp] =%d", hdi2ms_session_information->ms_item_state);
        OSSemPost(hdi2ms_session_information->sync_sem);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection %d ConfigComponent Notification arrived Status = %d!! ", xconnection, status);
    }
    else
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to find HDI2MS session associated with xconnection %d !! ", xconnection);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"VOID");
}

/*******************************************************************************
 *
 *  Function Name : SHIM_MSHandleErrorEvents
 *  Description   : Handling the MS error events from the MS call the corresponding ip callback CORE api.
 *
 *  Parameters    : XCONNECTION xconnection
 *                         MS_STATUS status
 *                         MS_ITEM_STATE state
 *   Changes       : None
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
HDI_STATUS SHIM_MSHandleErrorEvents( XCONNECTION xconnection,MS_STATUS status, MS_ITEM_STATE state)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    SHIM_IP_EVENT_DATA              Event_Data;
    SHIM_MS_STATUS                    ShimError = SHIM_MS_STATUS_OK;
    HDI_STATUS                     hdistatus = OK;

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

    if ( NULL == hdi2ms_session_information )
    {
       MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"hdi2ms_session_information is null");
        return NOT_OK;
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d,  Status = %d state = %d",
                                                    xconnection, status,state);
    switch ( state )
    {
        case MS_ITEM_ERROR:
        case MS_ITEM_UNSOLICITED_ERROR:
        {
            /* MS Error Status is assigned as it is since the same error is given without change to CORE,
               * but make sure if any changes done in the MS_STATUS in the future should be reflected in the SHIM_MS_STATUS also
              */
            hdistatus = SHIM_MSConvertMSErrorCodes(status, &ShimError );
            if ( OK != hdistatus )
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid MS Error code:%d",hdistatus);
            }
            Event_Data.shim_ms_status = ShimError;
            if((SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_CLIENT)
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                || ( hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
#endif /* SHIM_IP_UDP_MULTICAST */
                )
            {
                if ( NULL != hdi2ms_session_information->ip_event_callback )
                {
#ifdef SHIM_IP_UDP_MULTICAST
                    if(hdi2ms_session_information->xconn_type == MS_XCON_TYPE_UDP_TO_DEMUX)
                    {
                         int tuneshareIndex;
                         for(tuneshareIndex = 0; tuneshareIndex < MemoryFEDevice[hdi2ms_session_information->device_info.producer].num_shares; tuneshareIndex++)
                         {
                              if(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex] != XCONNECTION_INVALID)
                              (hdi2ms_session_information->ip_event_callback)(MemoryFEDevice[hdi2ms_session_information->device_info.producer].xconnection[tuneshareIndex], SHIM_IP_EVENT_TYPE_PLAY_ERROR,&Event_Data, sizeof(SHIM_IP_EVENT_DATA));
                         }
                    }
                    else
#endif /* SHIM_IP_UDP_MULTICAST */
                    {
                         (hdi2ms_session_information->ip_event_callback)(xconnection, SHIM_IP_EVENT_TYPE_PLAY_ERROR, &Event_Data, sizeof(SHIM_IP_EVENT_DATA));
                    }
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ip_event_callback is null");
                }
            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No HTTP player is defined");
            }
        }
        break;

        default:
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown error from MS");
            hdistatus = NOT_OK;
        }
   }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);
   return hdistatus;
}
#endif /* SHIM_IP_HTTP_TS_PLAYBACK */


/*******************************************************************************
 *
 *  Function Name : SHIM_MSConvertMSErrorCodes
 *  Description   : Error codes from MS converted to the SHIM related error code to pass to CORE
 *
 *  Parameters    : MS_STATUS status
 *                         SHIM_MS_STATUS *pShimError
 *  Changes       : Nothing
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS SHIM_MSConvertMSErrorCodes ( MS_STATUS status,SHIM_MS_STATUS *pShimError )
{
    HDI_STATUS retval = OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Status = %d pShimError:0x%x",status,pShimError);

    if ( NULL != pShimError )
    {
        switch ( status )
        {
            case MS_STATUS_OK:
                *pShimError = SHIM_MS_STATUS_OK;
                break;
            case    MS_STATUS_NOT_ALLOWED:
                *pShimError = SHIM_MS_STATUS_NOT_ALLOWED;
                break;
            case    MS_STATUS_OS_ERROR:
                *pShimError = SHIM_MS_STATUS_OS_ERROR;
                break;
            case    MS_STATUS_UNSUPPORTED_SPEED:
                *pShimError = SHIM_MS_STATUS_UNSUPPORTED_SPEED;
                break;
            case    MS_STATUS_POSITION_OUT_OF_BOUNDS:
                *pShimError = SHIM_MS_STATUS_POSITION_OUT_OF_BOUNDS;
                break;
            case    MS_STATUS_SET_SPEED_POSITION_ERROR:
                *pShimError = SHIM_MS_STATUS_SET_SPEED_POSITION_ERROR;
                break;
            case    MS_STATUS_TRICK_MODE_ERROR:
                *pShimError = SHIM_MS_STATUS_TRICK_MODE_ERROR;
                break;
            case    MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
                *pShimError = SHIM_MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR;
                break;
            case    MS_STATUS_DECODERS_ERROR:
                *pShimError = SHIM_MS_STATUS_DECODERS_ERROR;
                break;
            case    MS_STATUS_ES_FILTER_ERROR:
                *pShimError = SHIM_MS_STATUS_ES_FILTER_ERROR;
                break;
            case    MS_STATUS_DEMUX_INPUT_ERROR:
                *pShimError = SHIM_MS_STATUS_DEMUX_INPUT_ERROR;
                break;
            case    MS_STATUS_DEMUX_OUTPUT_ERROR:
                *pShimError = SHIM_MS_STATUS_DEMUX_OUTPUT_ERROR;
                break;
            case    MS_STATUS_DEMUX_REMUX_ERROR:
                *pShimError = SHIM_MS_STATUS_DEMUX_REMUX_ERROR;
                break;
            case    MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
                *pShimError = SHIM_MS_STATUS_DEMUX_OUTPUT_OVERFLOW;
                break;
            case    MS_STATUS_FILE_ERROR:
                *pShimError = SHIM_MS_STATUS_FILE_ERROR;
                break;
            case    MS_STATUS_FILE_READ_ERROR:
                *pShimError = SHIM_MS_STATUS_FILE_READ_ERROR;
                break;
            case    MS_STATUS_FILE_WRITE_ERROR:
                *pShimError = SHIM_MS_STATUS_FILE_WRITE_ERROR;
                break;
            case    MS_STATUS_NO_SPACE_ON_DISK:
                *pShimError = SHIM_MS_STATUS_NO_SPACE_ON_DISK;
                  break;
            case    MS_STATUS_BUFFER_ERROR:
                *pShimError = SHIM_MS_STATUS_BUFFER_ERROR;
                break;
            case    MS_STATUS_NETWORK_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_ERROR;
                break;
#if !defined(SHIM_IP_OTT_PLAYBACK) && !defined(SHIM_IP_OTT_VOD_PLAYBACK)
            case    MS_STATUS_NETWORK_TIMED_OUT:
                *pShimError = SHIM_MS_STATUS_NETWORK_TIMED_OUT;
                break;
            case    MS_STATUS_NETWORK_RESET:
                *pShimError = SHIM_MS_STATUS_NETWORK_RESET;
                break;
#endif
            case    MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE;
                break;
            case    MS_STATUS_NETWORK_IP_USER_ABORT:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_USER_ABORT;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_NO_DATA:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_TCP_ERROR;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_INTERNAL:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND;
                break;
            case    MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL;
                break;
            case    MS_STATUS_RESOLVE_DEVICE_ERROR:
                *pShimError = SHIM_MS_STATUS_RESOLVE_DEVICE_ERROR;
                break;
            case    MS_STATUS_MDI_ERROR:
                *pShimError = SHIM_MS_STATUS_MDI_ERROR;
                break;
            case    MS_STATUS_CA_RANGE_ERROR:
                *pShimError = SHIM_MS_STATUS_CA_RANGE_ERROR;
                break;
            case    MS_STATUS_ERROR:
                *pShimError = SHIM_MS_STATUS_ERROR;
                break;
            case    MS_STATUS_INVALID_ITEM:
                *pShimError = SHIM_MS_STATUS_INVALID_ITEM;
                break;
            case    MS_STATUS_NO_MEMORY:
                *pShimError = SHIM_MS_STATUS_NO_MEMORY;
                break;
            case    MS_STATUS_NO_PECM:
                *pShimError = SHIM_MS_STATUS_NO_PECM;
                break;
            case    MS_STATUS_NOT_IMPLEMENTED:
                *pShimError = SHIM_MS_STATUS_NOT_IMPLEMENTED;
                break;
            case    MS_STATUS_FATAL_ERROR:
                *pShimError = SHIM_MS_STATUS_FATAL_ERROR;
                break;
#if defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
            case MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
                *pShimError = SHIM_MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
                break;
            case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE;
                break;
            case MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
                *pShimError = SHIM_MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE;
                break;
            case MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
                *pShimError = SHIM_MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE;
                break;
            case MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
                *pShimError = SHIM_MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
                break;
#endif /* SHIM_IP_OTT_PLAYBACK */
            case MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR:
                *pShimError = SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR;
                break;
            case MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR:
                *pShimError = SHIM_MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR;
                break;
            case MS_STATUS_AVCU_IO_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                 break;
            case MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR:
                *pShimError = SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                 break;
            case MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR:
                *pShimError = SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR;
                 break;
            case MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM:
                *pShimError = SHIM_MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM;
                break;
            case MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT:
                *pShimError = SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT;
                break;
            case MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE:
                *pShimError = SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE;
                break;
            case MS_STATUS_LAST:
                *pShimError = SHIM_MS_STATUS_LAST;
                break;
            default:
                *pShimError =  SHIM_MS_STATUS_UNKNOWN;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown error code from MS");
        }
    }
    else
    {
        retval = NOT_OK;
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"pShimError");
    }

   MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval:%d",retval);
   return retval;
}


/*******************************************************************************
 *
 *  Function Name : SHIM_CopyMSToSHIMUserCompInfo
 *  Description   : This is SHIM internal api, used to copy the MS user component info to the SHIM user
 * component info
 *
 *  Parameters    : SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *puserInfoComp
 *                         MS_USER_CONTENT_COMPONENT_DESCRIPTION    *pmsInfoComp
 *                       int num_comp
 *  Changes       : New api
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
HDI_STATUS SHIM_CopyMSToSHIMUserCompInfo(
                            SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *puserInfoComp,
                            MS_USER_CONTENT_COMPONENT_DESCRIPTION    *pmsInfoComp,
                            int num_comp)
{
    int count = 0;
    HDI_STATUS hdi_status = OK;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Status = %d pShimError:0x%x",puserInfoComp,pmsInfoComp,num_comp);
    if ( (NULL != puserInfoComp) && (NULL != pmsInfoComp) )
    {
        for ( count = 0;count < num_comp; ++count )
        {
            puserInfoComp[count].stream_id             =     pmsInfoComp[count].m_stream_id;
            puserInfoComp[count].component_type     =     pmsInfoComp[count].m_type;
             puserInfoComp[count].encoding             = SHIM_ConvertEncTypeMStoESDType(pmsInfoComp[count].m_encoding);
            memcpy(puserInfoComp[count].language,pmsInfoComp[count].m_language,SHIM_ISO_639_2B_LANG_SIZE);
        }
    }
    else
    {
        hdi_status = PARAMETER_ERROR;
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdi_status:%d",hdi_status);

   return hdi_status;
}
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

/*******************************************************************************
 *
 *  Function Name : SHIM_ConvertEncTypeMStoESDType
 *  Description   : This is SHIM internal api, used to convert encoding type from MS to ESD
 *
 *  Parameters    : MS_COMPONENT_ENCODING_TYPE msEncType
 *
 *
 *  Changes       : New api
 *  Returns       : UBYTE
 *
 ******************************************************************************/
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
UBYTE SHIM_ConvertEncTypeMStoESDType( MS_COMPONENT_ENCODING_TYPE msEncType )
{
    UBYTE ESDType = ESD_PRIVATE_DATA;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"msEncType:%d ",msEncType);

   /*For unsupported ESD type for now private data is given*/
    switch(msEncType)
    {
        case MS_COMPONENT_ENC_VIDEO_MPEG1:
            ESDType = ESD_VIDEO_MPEG1;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG2:
            ESDType = ESD_VIDEO;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG4:
            ESDType = ESD_VIDEO_MPEG4;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
            ESDType = ESD_VIDEO_MPEG4_P2;
            break;
        case MS_COMPONENT_ENC_VIDEO_VC1:
            ESDType = ESD_VIDEO_VC1;
            break;
        case MS_COMPONENT_ENC_VIDEO_HEVC:
            ESDType = ESD_VIDEO_HEVC;
            break;
        case    MS_COMPONENT_ENC_AUDIO_MPEG_ISO:
            ESDType = ESD_AUDIO;
            break;
        case    MS_COMPONENT_ENC_AUDIO_AAC_ADTS:
            ESDType = ESD_AUDIO_MPEG2_AAC;
            break;
        case    MS_COMPONENT_ENC_AUDIO_AAC_LOAS:
            ESDType = ESD_AUDIO_MPEG4_HE_AAC;
            break;
        case    MS_COMPONENT_ENC_AUDIO_AC3:
            ESDType = ESD_AUDIO_AC3;
            break;
        case    MS_COMPONENT_ENC_AUDIO_DTS:
            ESDType = ESD_PRIVATE_DATA;
            break;
        case    MS_COMPONENT_ENC_AUDIO_AC3_PLUS:
            ESDType = ESD_AUDIO_DOLBY_PLUS;
            break;
        case    MS_COMPONENT_ENC_AUDIO_DOLBY_TRUE_HD:
            ESDType = ESD_AUDIO_DOLBY_TRUE_HD;
            break;
        case    MS_COMPONENT_ENC_AUDIO_WMA9:
            ESDType = ESD_AUDIO_WMA9;
            break;
        case    MS_COMPONENT_ENC_AUDIO_WMA_PRO:
            ESDType = ESD_AUDIO_WMA_PRO;
            break;
        case    MS_COMPONENT_ENC_AUDIO_ANY:
            ESDType = ESD_PRIVATE_DATA;
            break;
        case    MS_COMPONENT_ENC_SUBS_TTML:
            ESDType = ESD_SUBTITLE_TTML;
            break;
        default:
            ESDType = ESD_PRIVATE_DATA;
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid MS ENC TYPE:%d ",msEncType);
    }

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"ESDType:%d ",ESDType);
    return ESDType;
}
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

/*******************************************************************************
 *
 *  Function Name : SHIM_ConvertEncTypeESDTypetoSHIM
 *  Description   : This is SHIM internal api, used to convert encoding type from ESD to SHIM internal
 *
 *  Parameters    : MS_COMPONENT_ENCODING_TYPE msEncType
 *
 *
 *  Changes       : New api
 *  Returns       : SHIM_HDI2MS_COMPONENT_ENCODING
 *
 ******************************************************************************/
SHIM_HDI2MS_COMPONENT_ENCODING  SHIM_ConvertEncTypeESDTypetoSHIM( UBYTE ESDType )
{
   SHIM_HDI2MS_COMPONENT_ENCODING CompEncType = SHIM_HDI2MS_ENCODING_INVALID;

   MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"ESDType:%d ",ESDType);

    switch(ESDType)
    {
       case    ESD_VIDEO_MPEG1:
       {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG1;
       }
         break;
        case ESD_VIDEO:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG2;
        }
        break;
        case ESD_VIDEO_HD:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG2_HD;
        }
            break;
        case ESD_VIDEO_MPEG4:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG4;
        }
        break;

        case ESD_VIDEO_MPEG4_P2:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_P2;
    }
            break;

        case ESD_VIDEO_VC1:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_VC1;
    }
            break;

        case ESD_VIDEO_MPEG4_HD:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_HD;
    }
            break;

        case ESD_VIDEO_SO_SPARK:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_SO_SPARK;
    }
            break;

        case ESD_VIDEO_ON2_VP6:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_ON2_VP6;
    }
            break;

        case ESD_VIDEO_YUV422:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_YUV422;
    }
            break;

        case ESD_VIDEO_YUV420:
    {
            CompEncType = SHIM_HDI2MS_ENCODING_VIDEO_YUV420;
    }
            break;

        case ESD_AUDIO:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_AUDIO_MPEG_ISO;
        }
        break;
        case ESD_AUDIO_AC3:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_AUDIO_AC3;
        }
        break;
        case ESD_AUDIO_DOLBY_PLUS:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_AUDIO_AC3_PLUS;
        }
        break;
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_AUDIO_AAC_LOAS;
        }
        break;
        case ESD_AUDIO_MPEG2_AAC:
        {
            CompEncType = SHIM_HDI2MS_ENCODING_AUDIO_AAC_ADTS;
        }
        break;
       case ESD_AUDIO_DOLBY_TRUE_HD:
        {
              CompEncType =  SHIM_HDI2MS_ENCODING_AUDIO_DOLBY_TRUE_HD;
        }
            break;
       case ESD_AUDIO_WMA9:
        {
              CompEncType =  SHIM_HDI2MS_ENCODING_AUDIO_WMA9;
        }
            break;
       case ESD_AUDIO_WMA_PRO:
        {
              CompEncType =  SHIM_HDI2MS_ENCODING_AUDIO_WMA_PRO;
        }
            break;
        case ESD_AUDIO_FLAC:
        {
           CompEncType =  SHIM_HDI2MS_ENCODING_AUDIO_FLAC;
        }
            break;
        case ESD_AUDIO_VORBIS:
        {
           CompEncType =  SHIM_HDI2MS_ENCODING_AUDIO_VORBIS;
        }
            break;
        case ESD_SUBTITLE_TTML:
        {
           CompEncType =  SHIM_HDI2MS_ENCODING_SUBTITLE_TTML;
        }
            break;
        case ESD_SUBTITLE:
         CompEncType =  SHIM_HDI2MS_ENCODING_SUBTITLE;
        default:
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid ESDType:%d ",ESDType);
            break;
    }
    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"SHIM CompEncType :%d ",CompEncType);

   return CompEncType;
}

/*******************************************************************************
 *
 *  Function Name : SHIM_IsHTTPPlayer
 *  Description   : This is SHIM internal api, used to check if the ms xconn type is HTTP player
 *
 *  Parameters    : MS_XCON_TYPE  xconn_type
 *
 *
 *  Changes       : New api
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SHIM_IsHTTPPlayer( MS_XCON_TYPE  xconn_type  )
{
    BOOLEAN bHttpPlayer = FALSE;
#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_OTT_VOD_PLAYBACK)
    switch(xconn_type)
    {
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
        case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
#endif /* SHIM_IP_HTTP_TS_PLAYBACK */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        case MS_XCON_TYPE_PLAY_USER_CONTENT:
        case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_OTT_PLAYBACK
        case    MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
        case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
            bHttpPlayer = TRUE;
            break;
        default:
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"MS xcon type is not HTTP player  [xcon type: %d] ",xconn_type);
            break;
    }
#else
    MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"No valid HTTP player defined%d ",xconn_type);
#endif

    return bHttpPlayer;
}
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SHIM_IsUsbCamPlayback
 *  Description   : This is SHIM internal api, used to check if the playback is USB CAM Playback
 *
 *  Parameters    : XCONNECTION xconn
 *
 *
 *  Changes       : New api
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SHIM_IsUsbCamPlayback(  XCONNECTION xconn )
{
    BOOLEAN bIsUsbCamPlay = FALSE;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%d", xconn);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconn);

    if ( hdi2ms_session_information == NULL )
    {
        return FALSE;
    }
    
    if (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_USB_CAM_LIVE)
    {
        bIsUsbCamPlay = TRUE;
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"USB CAM playback");
    }
    else
    {
        bIsUsbCamPlay = FALSE;
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Not USB CAM playback");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Is USB CAM playback = %d ", bIsUsbCamPlay);

    return bIsUsbCamPlay;
}
#endif
/*******************************************************************************
 *
 *  Function Name : SHIM_IsLocalPlayback
 *  Description   : This is SHIM internal api, used to check if the xconn type is local playback
 *
 *  Parameters    : XCONNECTION xconn
 *
 *
 *  Changes       : New api
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SHIM_IsLocalPlayback(  XCONNECTION xconn )
{
    BOOLEAN bIsLocalPlay = TRUE;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%d", xconn);

    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconn);

    if ( hdi2ms_session_information == NULL )
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid hdi2ms_session_information !!xconn:%d ",xconn);

        return TRUE;
    }

    if ((hdi2ms_session_information ->xconn_type != MS_XCON_TYPE_LOCAL_PLAYBACK)
#ifdef SHIM_TRANSCODING_FEATURE
       &&(hdi2ms_session_information ->xconn_type != MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET)
#endif /* SHIM_TRANSCODING_FEATURE */
#ifdef SHIM_SYNC_AND_GO_FEATURE
       && (hdi2ms_session_information ->xconn_type != MS_XCON_TYPE_TRANSCODE_TO_DISK)
#endif /* SHIM_SYNC_AND_GO_FEATURE */
       )
    {
        bIsLocalPlay = FALSE;
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Not Local playback");
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Local playback");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Is local playback = %d ", bIsLocalPlay);

    return bIsLocalPlay;
}



/****************************************************************************/
/*  FUNCTION    :   HDISHIM_SetXconnParam()                                      */
/*  DESCRIPTION :                                                           */
/*                                                                          */
/*                                                                          */
/*  INPUTS      :   xconnection                                             */
/*                  param_info_type                                         */
/*                  param_info                                              */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/

HDI_STATUS HDISHIM_SetXconnParam(XCONNECTION xconnection , PARAM_INFO_TYPE param_info_type, void *param_info)
{

     /* Declare Local variables required */
     SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
     HDI_STATUS status = OK;
     DEVICE_NO  device_no;
     PRODUCER_DEV_TYPE   x_prod_type;
     DEVICE_NO           x_prod_dev_no;
     CONSUMER_DEV_TYPE   x_cons_type;
     DEVICE_NO           x_cons_dev_no;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

     MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"XConnection = %d",xconnection);

    status = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(status != OK)
    {
        MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u", status);
        return NOT_OK;
    }

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
         status =  COREGetProducerDevInfo(
                        xconnection,
                        &prod_dev_type,
                        &prod_sub_type);


         if (OK != status )
         {
              MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xconnection);
         }

         if((prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE) || (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD))
         {
                xconnection =  SHIM_GetDummyXconnetion(x_prod_type, x_prod_dev_no, xconnection);
         }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))*/

     hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

     do
     {

         /*  param checks */
         if (hdi2ms_session_information == NULL)
         {
             MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"hdi2ms_session_information is NULL , xcon : %lx !!!",xconnection);
             status = PARAMETER_ERROR;
             break;
         }

         switch(param_info_type)
         {

             case PARAM_DRM_LICENSE_IDENTIFIER:
                 {

                     if(param_info == NULL)
                     {
                         hdi2ms_session_information->drm_license_identifier = NULL;
                         MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "param_info is NULL");

                     }
                     else
                     {
                         char *temp_info = NULL;
                         temp_info = (char *)param_info;
                         hdi2ms_session_information->drm_license_identifier = (char *)malloc(sizeof(char) * (strlen(temp_info) + 1));
                         if ( hdi2ms_session_information->drm_license_identifier  == NULL )
                         {
                             MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," malloc failed ");
                             status = NOT_OK;
                             break;
                         }
                         strcpy((char *)hdi2ms_session_information->drm_license_identifier,temp_info);
                     }



                     if ( 0
#ifdef SHIM_IP_OTT_PLAYBACK
             || (MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
             || (MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD == hdi2ms_session_information->xconn_type)
#endif
#ifdef SHIM_TRANSCODING_FEATURE
             || ( MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == hdi2ms_session_information ->xconn_type )
#endif
#ifdef SHIM_SYNC_AND_GO_FEATURE
                        || (MS_XCON_TYPE_TRANSCODE_TO_DISK == hdi2ms_session_information ->xconn_type)
                        || (MS_XCON_TYPE_TRANSFER_TO_NET == hdi2ms_session_information ->xconn_type )
#endif /* SHIM_SYNC_AND_GO_FEATURE */
#ifdef SHIM_LIVE_TO_NET_STREAMING
                    || (MS_XCON_TYPE_LIVE_TO_NET == hdi2ms_session_information ->xconn_type )
                    || (MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT == hdi2ms_session_information ->xconn_type )
#endif /* SHIM_LIVE_TO_NET_STREAMING */
                    || (MS_XCON_TYPE_PLAYBACK_TO_NETWORK == hdi2ms_session_information ->xconn_type )
                    || (MS_XCON_TYPE_PLAYBACK_TO_CD == hdi2ms_session_information ->xconn_type )
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
                    || (MS_XCON_TYPE_STREAM_FROM_NETWORK == hdi2ms_session_information ->xconn_type )
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
#ifdef SHIM_PVR_WITH_DRM
				|| ( MS_XCON_TYPE_LOCAL_RECORD == hdi2ms_session_information ->xconn_type )
				|| ( MS_XCON_TYPE_LOCAL_PLAYBACK== hdi2ms_session_information ->xconn_type )
#endif
                        ||(MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD==hdi2ms_session_information ->xconn_type)
                     )
                     {
                         hdi2ms_session_information->device_info.prepareItemCount = 2;


						 if(MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD == hdi2ms_session_information ->xconn_type )
						 {
						 	hdi2ms_session_information->device_info.consumer = x_cons_dev_no;
							hdi2ms_session_information->device_info.producer = x_prod_dev_no;
							hdi2ms_session_information->device_info.demux = device_no;
							hdi2ms_session_information->device_info.prod_dev_type =x_prod_type;
							hdi2ms_session_information->device_info.cons_dev_type = x_cons_type;


						 }

                        if( OK != HDI2MSPrepareItem ( hdi2ms_session_information ->xconnection,hdi2ms_session_information->device_info) )
                        {
                           MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," PrepareItem2 failed ");
                           status = NOT_OK;
                        }
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
                    if(MS_XCON_TYPE_STREAM_FROM_NETWORK == hdi2ms_session_information ->xconn_type )
                    	{
                         hdi2ms_session_information->device_info.prepareItemCount = 3;

                        if( OK != HDI2MSPrepareItem ( hdi2ms_session_information ->xconnection,hdi2ms_session_information->device_info) )
                        {
                           MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," PrepareItem3 failed ");
                           status = NOT_OK;
                        }
                        else
                        {
                            /*IP Client - call MS Run Item irrespective of decoder start/stop to continue the streaming*/
                            if(OK != HDI2MSRunItem(hdi2ms_session_information ->xconnection))
                            {
                                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," HDI2MSRunItem failed ");
                                status = NOT_OK;
                            }
                        }
                    	}
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
                     }


                     MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," DRM License Identifier => %s ",(char *)hdi2ms_session_information->drm_license_identifier);

                 }
                  break;

             default:
                 MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Not Supported ");
                 break;

         }

     }while(0);

     MS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Returning %u", status);
     return status;

}

HDI_STATUS HDI2MSTriggerRefreshStream(XCONNECTION xconnection, MS_COMPONENT_TYPE comp_type)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    HDI_STATUS status = NOT_OK;
    UBYTE sem_err;
    VIDEO_STATE videoDecState;
    AUDIO_STATE audioDecState;
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
    bool bstartDecoders = TRUE;

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Xconnection = %d stream_type = %d",xconnection,comp_type);

    do
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconnection);

        if(NULL == hdi2ms_session_information)
        {
            MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to map xconnection to HDI2MS Session");
            break;
        }

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"In HDI2MSTriggerRefreshStream xconn_type %d state %d\n",hdi2ms_session_information->xconn_type,hdi2ms_session_information->ms_item_state);

        /* Position can be set in MS_ITEM_PREPARED state */

        if((hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE)
        || (hdi2ms_session_information->xconn_type == MS_XCON_TYPE_LOCAL_PLAYBACK))
        {
           if(hdi2ms_session_information->ms_item_state == MS_ITEM_STATE_INVALID)
           {
               UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
               status = OK;
               MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
               break;
           }
        }
        else
        {
            if(hdi2ms_session_information->ms_item_state < MS_ITEM_PREPARED)
            {
                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ITEM not PREPARED.. Xconn = %d State = %d", xconnection, hdi2ms_session_information->ms_item_state);
                break;
            }
        }

        UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"In HDI2MSTriggerRefreshStream - MS_TriggerRefreshStream\n");

        MS_TriggerRefreshStream(xconnection,comp_type);
#ifdef SHIM_HTTP_ASYNC_INTERFACE_HANDLING
        if(SHIM_IsHTTPPlayer(hdi2ms_session_information->xconn_type))
        {
            status = ASYNCHRONOUS;
            MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Returning ASYNC for Set Position");
        }
        else
#endif /* SHIM_HTTP_ASYNC_INTERFACE_HANDLING */
        {
            OSSemPend(hdi2ms_session_information->sync_sem_Posit, MS_RESPONSE_TIMEOUT_IN_TICKS, &sem_err);

            if(sem_err != OS_NO_ERR)
            {
                LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

                hdi2ms_session_information->ms_item_state = MS_ITEM_STATE_LAST;
                hdi2ms_session_information->ms_status = MS_STATUS_LAST;

                UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            }
            else
            {
                status = OK;
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SUCCESS !!!");
            }
        }

        MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"In HDI2MSTriggerRefreshStream - MS_TriggerRefreshStream status %d\n",status);

        LOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
        COREResolveXconnectionXt(xconnection,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */


        SHIMGetVideoDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &videoDecState);

        SHIMGetAudioDecoderState(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                                gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                0,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                                &audioDecState);

        if( hdi2ms_session_information->ms_item_state == MS_ITEM_RUNNING )
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
            if(bstartDecoders && hdi2ms_session_information->bIsSHIMStoppedDecoders)
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Starting decoders for Xconn = %d,Videodecoderstatus=%d ,Audiodecoderstatus=%d bstartDecoders:%d bIsSHIMStoppedDecoders :%d ", xconnection,videoDecState,audioDecState,bstartDecoders,hdi2ms_session_information->bIsSHIMStoppedDecoders);
                if((status=StartDecoders(xconnection))==OK)
                {
                    hdi2ms_session_information->bIsSHIMStoppedDecoders=FALSE;
                }
                else
                {
                    MS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"StartDecoders failed!! when shim is trying to start the decoder which it has stopped earlier");
                }

            }
            else
            {
                MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Xconn = %d, Videodecoder status=%d Audiodecoderstatus=%d, bIsSHIMStoppedDecoders :%d, bstartDecoders=%d ", xconnection,videoDecState,audioDecState,hdi2ms_session_information->bIsSHIMStoppedDecoders,bstartDecoders);
            }
        }
        else
        {
            UNLOCK_HDI2MS_SESSION_INFO_DATA_STRUCT(hdi2ms_session_information->MS_Session_Lock);
        }

    }while(FALSE);

    MS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;

}

#if defined (SHIM_TRANSCODING_FEATURE) || defined (SHIM_LIVE_TO_NET_STREAMING)
void  MS2HDICB_GetPatPmt(XCONNECTION xconnection,MS_PAT_AND_PMT *p_pat_pmt_data)
{
   int retval = OK;
   SHIM_MS_PAT_AND_PMT  shim_pat_pmt_data;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%x", xconnection);

   if ( p_pat_pmt_data != NULL )
  {
       memset(&shim_pat_pmt_data,0x0,sizeof(SHIM_MS_PAT_AND_PMT));

      if (OK != COREGetPatPMTContent(xconnection,  &shim_pat_pmt_data) )
      {
         MS_DBG(ALL_FEATURES,LOG_ERROR,"CORE_GetPatPMTContent failed");
         retval = NOT_OK;
      }
      else
      {
         MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CORE_GetPatPMTContent success pmt:%x pmt_size:%d pat:%x pat_size:%d"
                                                                  ,shim_pat_pmt_data .pmt
                                                                  ,shim_pat_pmt_data .pmt_size
                                                                  ,shim_pat_pmt_data .pat
                                                                  ,shim_pat_pmt_data .pat_size);

         p_pat_pmt_data ->pmt = shim_pat_pmt_data .pmt;
         p_pat_pmt_data ->pmt_size = shim_pat_pmt_data .pmt_size;
         p_pat_pmt_data ->pat = shim_pat_pmt_data .pat;
         p_pat_pmt_data ->pat_size = shim_pat_pmt_data .pat_size;
      }
   }
   else
   {
         MS_DBG(ALL_FEATURES,LOG_ERROR,"p_pat_pmt_data is null");
         retval = NOT_OK;
   }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", retval);

   return ;
}

HDI_STATUS   HDI2MSSetPATPMTHandle(XCONNECTION xconnection)
{
    HDI_STATUS hdi_status = OK;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%x", xconnection);

    if ( OK != MS_SetPatAndPmtHandle(xconnection) )
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"MS_SetPatAndPmtHandle failed");
        hdi_status = NOT_OK;
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"MS_SetPatAndPmtHandle success");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", hdi_status);
    return hdi_status;
}

HDI_STATUS HDI2MSSendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update)
{
    HDI_STATUS hdi_status = OK;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%x, app_info :%s is_update:%d", xconnection, app_info, is_update);

    if ( OK != MS_SendAppInfo(xconnection,app_info,is_update) )
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"MS_SendAppInfo failed");
        hdi_status = NOT_OK;
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"MS_SendAppInfo success");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", hdi_status);
    return hdi_status;


}

HDI_STATUS HDI2MSSetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status)
{
    HDI_STATUS hdi_status = OK;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%x, growing_status :%d", xconnection, growing_status);

    if ( OK != MS_SetGrowingStatus(xconnection,growing_status) )
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"MS_SetGrowingStatus failed");
        hdi_status = NOT_OK;
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"MS_SetGrowingStatus success");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", hdi_status);
    return hdi_status;

}


#endif /* SHIM_TRANSCODING_FEATURE || SHIM_LIVE_TO_NET_STREAMING */

#ifdef SHIM_USB_TUNER_SUPPORT
int USBTuner_GetBufferSize(XCONNECTION xcon, uint32_t *tsBufferSize)
{
    HDI_STATUS retval = OK;
    int fd;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%d tsBufferSize:0x%x", xcon,tsBufferSize);

    if ( NULL != tsBufferSize )
    {
        if (-1 != (fd =  SHIM_GetFDByXconnNum(xcon,TRUE)))
        {
            retval = xusb_tuner_get_buffer_size(fd,tsBufferSize);

            if ( OK != retval )
            {
                MS_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_get_buffer_size failed for fd:%d",fd);
                retval = NOT_OK;
            }
            else
            {
                MS_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_get_buffer_size tsBufferSize:%lu",*tsBufferSize);
            }
        }
        else
        {
            MS_DBG(ALL_FEATURES,LOG_ERROR,"SHIM_GetFDByXconnNum failed xcon:%u",xcon);
            retval = NOT_OK;
        }
    }
    else
    {
       MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"tsBufferSize is null");
       retval = NOT_OK;
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", retval);

    return retval;
}


int USBTuner_Configure(XCONNECTION             xcon,
          uint32_t                    alignment,
          void*                       tsBuffer,
          MS_USBTUNER_DATA_READY_CALLBACK      dataReadyCallback,
          uint32_t*                   jitter)
{
    int fd;
    int retval = OK;
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    XCONNECTION     tempxconn;


    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon :%d alignment:%u tsBufferSize:0x%x dataReadyCallback:0x%x jitter:0x%x"
                                                                            , xcon,alignment,dataReadyCallback,jitter);

    if ( (NULL !=  tsBuffer) && ( NULL != jitter ) )
    {
        fd = SHIM_GetFDByXconnNum(xcon,TRUE);

        if ( -1 != fd )
        {
            retval = xusb_tuner_configure (
                                                fd,
                                                alignment,
                                                tsBuffer,
                                                (USB_TUNER_DATA_XFER_FN)USBTuner_data_ready,
                                                jitter );

              if ( -1 != retval )
              {
                    MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"xusb_tuner_configure success tsBuffer:0x%x jitter:%u",tsBuffer,*jitter);
                    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xcon);

                   if ( hdi2ms_session_information == NULL )
                   {
                        MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid hdi2ms_session_information !!xconn:%d ",xcon);

                     retval = NOT_OK;
                   }
                   else
                    {
                        DEVICE_NO           demux_device;
                        PRODUCER_DEV_TYPE   prod_type;
                        DEVICE_NO           prod_device;
                        CONSUMER_DEV_TYPE   cons_type;
                        DEVICE_NO           cons_device;

                        tempxconn = SHIM_GetOrgXconnByDummyXconn( xcon);

                        if ( XCONNECTION_INVALID != tempxconn )
                        {
                            if ( COREResolveXconnectionXt (  tempxconn,
                                                                        &demux_device,
                                                                        &prod_type,
                                                                        &prod_device,
                                                                        &cons_type,
                                                                        &cons_device ) == OK )
                            {
                                SHIM_SetUserClockSyncJitterValue(cons_device, *jitter);
                            }
                            else
                            {
                                MS_DBG(ALL_FEATURES,LOG_ERROR,"COREResolveXconnectionXt failed");
                            }
                        }
                        else
                        {
                            MS_DBG(ALL_FEATURES,LOG_ERROR,"SHIM_GetOrgXconnByDummyXconn returned error tempxconn:%u",tempxconn);
                        }


                        hdi2ms_session_information ->usbdataReadyCallback = dataReadyCallback;
                    }
              }
              else
              {
                    MS_DBG(ALL_FEATURES,LOG_ERROR,"xusb_tuner_configure failed xcon:%u",xcon);
                    retval = NOT_OK;
              }
        }
        else
        {
            MS_DBG(ALL_FEATURES,LOG_ERROR,"SHIM_GetFDByXconnNum failed xcon:%u",xcon);
            retval = NOT_OK;
        }
    }
    else
    {
      retval = NOT_OK;
      MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid tsBuffer or jitter address");
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"retval = %d ", retval);

    return retval;
}


void USBTuner_data_ready(int fd,uint32_t chunkListID,uint32_t numChunks,XUSBTunerChunkDescriptor *chunkList)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    XCONNECTION xconn;


    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"fd:%d chunkListID:%u numChunks:%u chunkList:0x%x"
                                                                            ,fd,chunkListID,numChunks,chunkList );
    /*If the multiple xconnection is used for the same fd and ms is also configuring for multiple xconn than the logic
     * has to be modified accordingly
     */
    xconn = SHIM_FirstGetXconnByFD(fd, TRUE);

    if ( XCONNECTION_INVALID != xconn )
    {
        hdi2ms_session_information = MapxConnectionToHdi2MsSession(xconn);

         MS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"for xconn:%u",xconn);

        if ( NULL !=  hdi2ms_session_information )
        {
            if (  NULL != hdi2ms_session_information ->usbdataReadyCallback )
            {
                hdi2ms_session_information ->usbdataReadyCallback(     xconn,
                                                                                                 chunkListID,
                                                                                                  numChunks,
                                                                                                   chunkList );
            }
            else
            {
                MS_DBG(ALL_FEATURES,LOG_ERROR,"hdi2ms_session_information ->usbdataReadyCallback is null");
            }
        }
        else
        {
            MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid hdi2ms_session_information:%x",hdi2ms_session_information);
        }
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid xconn:%u",xconn);
    }

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");

    return;

}



void USBTuner_TransferComplete(
                        XCONNECTION     xcon,
              uint32_t      chunkListID)
{
    int fd= -1;
    HDI_STATUS errvalue  = OK;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon  :%u chunkListID:%u",xcon,chunkListID);

    fd = SHIM_GetFDByXconnNum(xcon,TRUE);

    if (-1 != fd)
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"tuner fd:%u",fd);

        xusb_tuner_transfer_complete(fd,chunkListID);
    }
    else
    {
        MS_DBG(ALL_FEATURES,LOG_ERROR,"Invalid fd:%d",fd);
        errvalue = NOT_OK;
    }
    MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"errvalue :%d",errvalue);

    return;
}

void USBTuner_Stop(XCONNECTION xcon)
{
    int tunerfd = -1;
    HDI_STATUS errvalue = OK;

    MS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"xcon  :%u",xcon);

    tunerfd = SHIM_GetFDByXconnNum(xcon,TRUE);

    if ( -1 != tunerfd )
    {
        MS_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"tunerfd :%u",tunerfd );
        xusb_tuner_transfer_stop ( tunerfd );
    }
    else
    {
        errvalue = NOT_OK;
    }

   MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"errvalue",errvalue);

   return;
}

#endif /* SHIM_USB_TUNER_SUPPORT */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
BOOLEAN IsFusionRecording(XCONNECTION xcon)
{
    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;
    BOOLEAN isFusion=FALSE;
    hdi2ms_session_information = MapxConnectionToHdi2MsSession(xcon);
    if(hdi2ms_session_information != NULL)
    {
        isFusion = hdi2ms_session_information->bIsFusionRecording;
    }
    return isFusion;
}
#endif /*FUSION_PVR_PLAYBACK_SUPPORT*/
