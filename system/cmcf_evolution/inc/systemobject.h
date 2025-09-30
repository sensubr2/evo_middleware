/*
    Copyright (c) NDS Limited 2005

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
 * @brief System object (SYSTEMOBJECT) - System Object Interface
 *
 * This Interface allows clients within the system to control the life cycle of
 * system objects and access instantiated system objects
 *
 *
*/

#ifndef SYSTEMOBJECT_H_
#define SYSTEMOBJECT_H_

#include "systemobject_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemlocator.h"
#include "systemutil_handle.h"
#include "systemutil_mempool.h"


#ifdef __cplusplus
extern "C" {
#endif

/** @cond PRIVATE_API */

/**
 @defgroup SYSTEMOBJECT_CFG SYSTEMOBJECT Configuration File Defines
 @{
*/

#define SYSTEMOBJECT_CFG_FILE                   "systemobject.cfg"  /*!< @brief System Object configuration file name */
#define SYSTEMOBJECT_POOL_PREFIX          		"SYSTEMOBJECT"         /*!< @brief Memory pool name */

/** @} */

/** @endcond PRIVATE_API */

/** @cond PUBLIC_API */

/**
@if STANDALONE_ICD
@mainpage SYSTEMOBJECT_IF ICD Main Page
@par Darwin System Libraries Components
- @ref SYSTEMOBJECT_IF
@endif
*/

/**
 @defgroup SYSTEMOBJECT_IF SYSTEMOBJECT Interface
 @{
*/


#define OBJECT_TYPE_SHIFT                               (16U)   /*!< @brief Object type is left shifted by 16 bits */
#define PROPERTY_TYPE_SHIFT                             (12U)   /*!< @brief Object type is left shifted by 12 bits */

#define SYSTEMOBJECT_MAKEPROP(O_TYPE, P_TYPE, P_ID)     ((SYSTEMOBJECT_PROPID)(((O_TYPE) << OBJECT_TYPE_SHIFT) | ((P_TYPE) << PROPERTY_TYPE_SHIFT) | (P_ID)))
/*!< @brief Macro used to create System Object property ids

        Property ids are constructed as follows :
        @code
           <--32 BITS---------------------------------------------->
           +------+------+------+------+------+------+------+------+
           | 7654 | 3210 | 7654 | 3210 | 7654 | 3210 | 7654 | 3210 |
           |                           |      |                    |
           |         OBJECT TYPE       | PROP.|     PROPERTY ID    |
           |                           | TYPE |                    |
           +------+------+------+------+------+------+------+------+
        @endcode
*/


#define SYSTEMOBJECT_TYPE_SCI                           ((SYSTEMOBJECT_PROPID)0x0000)        /*!< @brief SystemObject Service component info */
#define SYSTEMOBJECT_TYPE_ESI                           ((SYSTEMOBJECT_PROPID)0x0001)        /*!< @brief SystemObject Elementary stream info */
#define SYSTEMOBJECT_TYPE_DSI                           ((SYSTEMOBJECT_PROPID)0x0002)        /*!< @brief SystemObject Delivery system info */
#define SYSTEMOBJECT_TYPE_SSI                           ((SYSTEMOBJECT_PROPID)0x0003)        /*!< @brief SystemObject Signal status info */
#define SYSTEMOBJECT_TYPE_STI                           ((SYSTEMOBJECT_PROPID)0x0004)        /*!< @brief SystemObject SubTitle info */
#define SYSTEMOBJECT_TYPE_DBI                           ((SYSTEMOBJECT_PROPID)0x0005)        /*!< @brief SystemObject Data broadcast info */
#define SYSTEMOBJECT_TYPE_SEI                           ((SYSTEMOBJECT_PROPID)0x0006)        /*!< @brief SystemObject Service event info */
#define SYSTEMOBJECT_TYPE_SPI                           ((SYSTEMOBJECT_PROPID)0x0007)        /*!< @brief SystemObject Speed position info */
#define SYSTEMOBJECT_TYPE_VSI                           ((SYSTEMOBJECT_PROPID)0x0008)        /*!< @brief SystemObject Video status info */
#define SYSTEMOBJECT_TYPE_ASI                           ((SYSTEMOBJECT_PROPID)0x0009)        /*!< @brief SystemObject Audio status info */
#define SYSTEMOBJECT_TYPE_CACI                          ((SYSTEMOBJECT_PROPID)0x000A)        /*!< @brief SystemObject Conditional access control info */
#define SYSTEMOBJECT_TYPE_CASI                          ((SYSTEMOBJECT_PROPID)0x000B)        /*!< @brief SystemObject Conditional access status info */
#define SYSTEMOBJECT_TYPE_VRSI                          ((SYSTEMOBJECT_PROPID)0x000C)        /*!< @brief SystemObject Viewing and Recording status info */
#define SYSTEMOBJECT_TYPE_ISO                           ((SYSTEMOBJECT_PROPID)0x000D)        /*!< @brief SystemObject ISO639 info */
#define SYSTEMOBJECT_TYPE_CAEI                          ((SYSTEMOBJECT_PROPID)0x000E)        /*!< @brief SystemObject Conditional access entitlement info */
#define SYSTEMOBJECT_TYPE_CPI                           ((SYSTEMOBJECT_PROPID)0x000F)        /*!< @brief SystemObject Copy Protection info */
#define SYSTEMOBJECT_TYPE_CAMI                          ((SYSTEMOBJECT_PROPID)0x0010)        /*!< @brief SystemObject Conditional access management info */
#define SYSTEMOBJECT_TYPE_CATI                          ((SYSTEMOBJECT_PROPID)0x0011)        /*!< @brief SystemObject Conditional access table info. CATI object is a container for CAMI objects only, so has no property ids */
#define SYSTEMOBJECT_TYPE_NSI                           ((SYSTEMOBJECT_PROPID)0x0012)        /*!< @brief SystemObject Network Status info */
#define SYSTEMOBJECT_TYPE_AVI                           ((SYSTEMOBJECT_PROPID)0x0013)        /*!< @brief SystemObject Advance Frames Info */
#define SYSTEMOBJECT_TYPE_EOCI                          ((SYSTEMOBJECT_PROPID)0x0014)        /*!< @brief SystemObject Edge Of Content Info */
#define SYSTEMOBJECT_TYPE_TTI                           ((SYSTEMOBJECT_PROPID)0x0015)        /*!< @brief SystemObject TeleText info */
#define SYSTEMOBJECT_TYPE_CCI                           ((SYSTEMOBJECT_PROPID)0x0016)        /*!< @brief SystemObject Carousel Control Info */
#define SYSTEMOBJECT_TYPE_DVBCSI                        ((SYSTEMOBJECT_PROPID)0x0017)        /*!< @brief SystemObject DVB Carousel Status Info */
#define SYSTEMOBJECT_TYPE_CARI                          ((SYSTEMOBJECT_PROPID)0x0018)        /*!< @brief SystemObject CA Record Info */
#define SYSTEMOBJECT_TYPE_SFSI                          ((SYSTEMOBJECT_PROPID)0x0019)        /*!< @brief SystemObject Satellite Frequential Scan Info */
#define SYSTEMOBJECT_TYPE_SDSI                          ((SYSTEMOBJECT_PROPID)0x001A)        /*!< @brief SystemObject DVB-S Delivery System Info */
#define SYSTEMOBJECT_TYPE_S2DSI                         ((SYSTEMOBJECT_PROPID)0x001B)        /*!< @brief SystemObject DVB-S2 Delivery System Info */
#define SYSTEMOBJECT_TYPE_CAVI                          ((SYSTEMOBJECT_PROPID)0x001C)        /*!< @brief SystemObject CA VGC Info */
#define SYSTEMOBJECT_TYPE_CDSI                          ((SYSTEMOBJECT_PROPID)0x001D)        /*!< @brief SystemObject Cable Delivery System Info */
#define SYSTEMOBJECT_TYPE_CFSI                          ((SYSTEMOBJECT_PROPID)0x001E)        /*!< @brief SystemObject Cable Frequential Scan Info */
#define SYSTEMOBJECT_TYPE_OTVCI                         ((SYSTEMOBJECT_PROPID)0x001F)        /*!< @brief SystemObject Open TV Carousel Info */
#define SYSTEMOBJECT_TYPE_STSI                          ((SYSTEMOBJECT_PROPID)0x0020)        /*!< @brief SystemObject Subtitle Status Info */
#define SYSTEMOBJECT_TYPE_OTVCSI                        ((SYSTEMOBJECT_PROPID)0x0021)        /*!< @brief SystemObject Open TV Carousel Status Info */
#define SYSTEMOBJECT_TYPE_MSSI                          ((SYSTEMOBJECT_PROPID)0x0022)        /*!< @brief SystemObject Media Streaming Status Info */
#define SYSTEMOBJECT_TYPE_TTSI                          ((SYSTEMOBJECT_PROPID)0x0023)        /*!< @brief SystemObject Teletext Status Info */
#define SYSTEMOBJECT_TYPE_TSI                           ((SYSTEMOBJECT_PROPID)0x0024)        /*!< @brief SystemObject Transport Stream Info */
#define SYSTEMOBJECT_TYPE_CAPI                          ((SYSTEMOBJECT_PROPID)0x0025)        /*!< @brief SystemObject CA Playback Info */
#define SYSTEMOBJECT_TYPE_SAI                           ((SYSTEMOBJECT_PROPID)0x0026)        /*!< @brief SystemObject Service Application Info */
#define SYSTEMOBJECT_TYPE_ECI                           ((SYSTEMOBJECT_PROPID)0x0027)        /*!< @brief SystemObject Event component  Info */
#define SYSTEMOBJECT_TYPE_SCSI                          ((SYSTEMOBJECT_PROPID)0x0028)        /*!< @brief SystemObject Service Component Selection Info */
#define SYSTEMOBJECT_TYPE_S2FSI                         ((SYSTEMOBJECT_PROPID)0x0029)        /*!< @brief SystemObject Dvb-S2 Frequential Scan Info */
#define SYSTEMOBJECT_TYPE_AVCI                          ((SYSTEMOBJECT_PROPID)0x002A)        /*!< @brief SystemObject AVC Info */
#define SYSTEMOBJECT_TYPE_DTTDSI                        ((SYSTEMOBJECT_PROPID)0x002B)        /*!< @brief SystemObject DTT Delivery System Info*/
#define SYSTEMOBJECT_TYPE_MHCDBI                        ((SYSTEMOBJECT_PROPID)0x002C)        /*!< @brief SystemObject MHC Data Broadcast ID descriptor */
#define SYSTEMOBJECT_TYPE_MHCCI                         ((SYSTEMOBJECT_PROPID)0x002D)        /*!< @brief SystemObject MH Carousel Control Info */
#define SYSTEMOBJECT_TYPE_MHCSI                         ((SYSTEMOBJECT_PROPID)0x002E)        /*!< @brief SystemObject MH Carousel Status Info */
#define SYSTEMOBJECT_TYPE_DSCI                          ((SYSTEMOBJECT_PROPID)0x002F)        /*!< @brief SystemObject Data Service Component Info */
#define SYSTEMOBJECT_TYPE_MESI                          ((SYSTEMOBJECT_PROPID)0x0030)        /*!< @brief SystemObject Media Elementary Stream Info */
#define SYSTEMOBJECT_TYPE_MSCI                          ((SYSTEMOBJECT_PROPID)0x0031)        /*!< @brief SystemObject Media Stream Components Info */
#define SYSTEMOBJECT_TYPE_PSI                           ((SYSTEMOBJECT_PROPID)0x0032)        /*!< @brief SystemObject Programme Stream Info */
#define SYSTEMOBJECT_TYPE_SSO                           ((SYSTEMOBJECT_PROPID)0x0033)        /*!< @brief SystemObject Service Status Object */
#define SYSTEMOBJECT_TYPE_PPI                           ((SYSTEMOBJECT_PROPID)0x0034)        /*!< @brief SystemObject Pin Period Info */
#define SYSTEMOBJECT_TYPE_MSTI                          ((SYSTEMOBJECT_PROPID)0x0035)        /*!< @brief SystemObject Media Subtitle Info */
#define SYSTEMOBJECT_TYPE_DRMI                          ((SYSTEMOBJECT_PROPID)0x0036)        /*!< @brief SystemObject Digital Right Management Information */
#define SYSTEMOBJECT_TYPE_DRMSI                         ((SYSTEMOBJECT_PROPID)0x0037)        /*!< @brief SystemObject Digital Right Management Status Information */
#define SYSTEMOBJECT_TYPE_EAC3I                         ((SYSTEMOBJECT_PROPID)0x0038)        /*!< @brief SystemObject Enhanced AC3 Information */
#define SYSTEMOBJECT_TYPE_PRMT                          ((SYSTEMOBJECT_PROPID)0x0039)        /*!< @brief PID remapping table for BDL Index Object import */
#define SYSTEMOBJECT_TYPE_PCMI                          ((SYSTEMOBJECT_PROPID)0x003A)        /*!< @brief SystemObject PCM Information */
#define SYSTEMOBJECT_TYPE_DTI                           ((SYSTEMOBJECT_PROPID)0x003B)        /*!< @brief SystemObject Display target Info */
#define SYSTEMOBJECT_TYPE_KAI                           ((SYSTEMOBJECT_PROPID)0x003C)        /*!< @brief SystemObject Keep Alive Info */
#define SYSTEMOBJECT_TYPE_SMI                           ((SYSTEMOBJECT_PROPID)0x003D)        /*!< @brief SystemObject Show message Info */
#define SYSTEMOBJECT_TYPE_ABRDSI                        ((SYSTEMOBJECT_PROPID)0x003E)        /*!< @brief SystemObject Adaptive Bit Rate DSI Info*/
#define SYSTEMOBJECT_TYPE_RTI                           ((SYSTEMOBJECT_PROPID)0x003F)        /*!< @brief SystemObject Record target Info */
#define SYSTEMOBJECT_TYPE_IPTVDSI                       ((SYSTEMOBJECT_PROPID)0x0040)        /*!< @brief SystemObject IPTV Delivery system info */
#define SYSTEMOBJECT_TYPE_DRMVI                         ((SYSTEMOBJECT_PROPID)0x0041)        /*!< @brief SystemObject Digital Right Management VGC Information*/
#define SYSTEMOBJECT_TYPE_EABR                          ((SYSTEMOBJECT_PROPID)0x0042)        /*!< @brief SystemObject Extended ABR(Adaptive Bit Rate) */
#define SYSTEMOBJECT_TYPE_CLCI                          ((SYSTEMOBJECT_PROPID)0x0043)        /*!< @brief SystemObject Closed Caption Information */
#define SYSTEMOBJECT_TYPE_CLCSI                         ((SYSTEMOBJECT_PROPID)0x0044)        /*!< @brief SystemObject Closed Caption Stream Information */
#define SYSTEMOBJECT_TYPE_CADI                          ((SYSTEMOBJECT_PROPID)0x0045)        /*!< @brief SystemObject CADI info */
#define SYSTEMOBJECT_TYPE_BRI                           ((SYSTEMOBJECT_PROPID)0x0046)        /*!< @brief SystemObject Bit Rate Information*/
#define SYSTEMOBJECT_TYPE_TXI                           ((SYSTEMOBJECT_PROPID)0x0047)        /*!< @brief SystemObject Transcoding Information */
#define SYSTEMOBJECT_TYPE_UNTI                          ((SYSTEMOBJECT_PROPID)0x0048)        /*!< @brief SystemObject Update Notification Table Info */
#define SYSTEMOBJECT_TYPE_UNTCI                         ((SYSTEMOBJECT_PROPID)0x0049)        /*!< @brief SystemObject UNT(Update Notification Table) Compatibility Info */
#define SYSTEMOBJECT_TYPE_SSUL                          ((SYSTEMOBJECT_PROPID)0x004A)        /*!< @brief SystemObject System Software Update location */
#define SYSTEMOBJECT_TYPE_SSUM                          ((SYSTEMOBJECT_PROPID)0x004B)        /*!< @brief SystemObject System Software Update message */
#define SYSTEMOBJECT_TYPE_UNTT                          ((SYSTEMOBJECT_PROPID)0x004C)        /*!< @brief SystemObject UNT(Update Notification Table) target */
#define SYSTEMOBJECT_TYPE_CONTI                         ((SYSTEMOBJECT_PROPID)0x004D)        /*!< @brief SystemObject Content Information */
#define SYSTEMOBJECT_TYPE_CDS                           ((SYSTEMOBJECT_PROPID)0x004E)        /*!< @brief SystemObject Code Download section */
#define SYSTEMOBJECT_TYPE_DPLTI                         ((SYSTEMOBJECT_PROPID)0x004F)        /*!< @brief SystemObject Dynamic Playlist Transition Info */
#define SYSTEMOBJECT_TYPE_DPLAI                         ((SYSTEMOBJECT_PROPID)0x0050)        /*!< @brief SystemObject Dynamic Playlist Asset Info */
#define SYSTEMOBJECT_TYPE_SDUI                          ((SYSTEMOBJECT_PROPID)0x0051)        /*!< @brief SystemObject Service Description Update Info */
#define SYSTEMOBJECT_TYPE_MSRI                          ((SYSTEMOBJECT_PROPID)0x0052)        /*!< @brief SystemObject Media Streaming Report Info */
#define SYSTEMOBJECT_TYPE_MSAD                          ((SYSTEMOBJECT_PROPID)0x0053)        /*!< @brief SystemObject Media Streaming ABR Diagnostics */
#define SYSTEMOBJECT_TYPE_UNTOUI                        ((SYSTEMOBJECT_PROPID)0x0054)        /*!< @brief SystemObject Update Notification Table Organization Unique Identifier */
#define SYSTEMOBJECT_TYPE_UNTHWC                        ((SYSTEMOBJECT_PROPID)0x0055)        /*!< @brief SystemObject Update Notification Table Hardware Compatibility */
#define SYSTEMOBJECT_TYPE_UNTSWC                        ((SYSTEMOBJECT_PROPID)0x0056)        /*!< @brief SystemObject Update Notification Table Software Compatibility */
#define SYSTEMOBJECT_TYPE_ABRI                          ((SYSTEMOBJECT_PROPID)0x0057)        /*!< @brief SystemObject ABR Info */
#define SYSTEMOBJECT_TYPE_DPLSI                         ((SYSTEMOBJECT_PROPID)0x0058)        /*!< @brief SystemObject DPL Speed Info */
#define SYSTEMOBJECT_TYPE_LASTVALUE                     ((SYSTEMOBJECT_PROPID)0x0059)        /*!< @brief SystemObject Last value for bounds checking */

#define SYSTEMOBJECT_TYPE_MIN_USER_DEFINED              ((SYSTEMOBJECT_PROPID)0x8000)        /*!< @brief SystemObject Lowest value for user defined types */

#define SYSTEMOBJECT_PROP_TYPE_I                        ((SYSTEMOBJECT_PROPID)0x0)        /*!< @brief DataType Integer */
#define SYSTEMOBJECT_PROP_TYPE_IA                       ((SYSTEMOBJECT_PROPID)0x1)        /*!< @brief DataType Integer Array */
#define SYSTEMOBJECT_PROP_TYPE_BA                       ((SYSTEMOBJECT_PROPID)0x2)        /*!< @brief DataType Byte Array */
#define SYSTEMOBJECT_PROP_TYPE_LANG                     ((SYSTEMOBJECT_PROPID)0x3)        /*!< @brief DataType Language */
#define SYSTEMOBJECT_PROP_TYPE_LOCATOR                  ((SYSTEMOBJECT_PROPID)0x4)        /*!< @brief DataType Locator */
#define SYSTEMOBJECT_PROP_TYPE_STRING                   ((SYSTEMOBJECT_PROPID)0x5)        /*!< @brief DataType String */
#define SYSTEMOBJECT_PROP_TYPE_BLOB                     ((SYSTEMOBJECT_PROPID)0x6)        /*!< @brief DataType Blob */
#define SYSTEMOBJECT_PROP_TYPE_LASTVALUE                ((SYSTEMOBJECT_PROPID)0x7)        /*!< @brief DataType Last value for bounds checking */


#define SYSTEMOBJECT_SCI_PROPID_I_PROGID                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief ServiceComponentInfo Program Identifier */
#define SYSTEMOBJECT_SCI_PROPID_I_VERSION               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief ServiceComponentInfo Version */
#define SYSTEMOBJECT_SCI_PROPID_I_PCRTPID               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief ServiceComponentInfo Program Clock Recovery PID */
#define SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief ServiceComponentInfo Service Status */
#define SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 4U)   /*!< @brief ServiceComponentInfo Streaming Policy */
#define SYSTEMOBJECT_SCI_PROPID_I_PMTTPID                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCI, SYSTEMOBJECT_PROP_TYPE_I, 5U)   /*!< @brief ServiceComponentInfo PMT PID */
#define SYSTEMOBJECT_SCI_NUM_INTEGERS                   (6U)


#define SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief ElementaryStreamInfo Component Id */
#define SYSTEMOBJECT_ESI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief ElementaryStreamInfo Component Type */
#define SYSTEMOBJECT_ESI_PROPID_I_ESTPID                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief ElementaryStreamInfo Component Tpid */
#define SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_TAG         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief ElementaryStreamInfo Component Tag  */
#define SYSTEMOBJECT_ESI_PROPID_I_FLAGS                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief ElementaryStreamInfo Flags */
#define SYSTEMOBJECT_ESI_PROPID_I_TRACK_TAG             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief ElementaryStreamInfo Track Tag */
#define SYSTEMOBJECT_ESI_PROPID_I_RULES_PID             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief ElementaryStreamInfo PID info for SCTE-35 rules */
#define SYSTEMOBJECT_ESI_PROPID_I_SPLICE_INSERT_PID     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 7U)     /*!< @brief ElementaryStreamInfo PID info for splice_insert commands */
#define SYSTEMOBJECT_ESI_PROPID_I_AUDIO_CHANNEL         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ESI, SYSTEMOBJECT_PROP_TYPE_I, 8U)     /*!< @brief ElementaryStreamInfo Audio Channel */

#define SYSTEMOBJECT_ESI_NUM_INTEGERS                   (9U)



#define SYSTEMOBJECT_DSI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief DeliverySystemInfo Type */
#define SYSTEMOBJECT_DSI_PROPID_I_FREQUENCY             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief DeliverySystemInfo Frequency  */
#define SYSTEMOBJECT_DSI_PROPID_I_MODULATION            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief DeliverySystemInfo Modulation type */
#define SYSTEMOBJECT_DSI_PROPID_I_SYMBOL_RATE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief DeliverySystemInfo Symbol Rate  */
#define SYSTEMOBJECT_DSI_PROPID_I_ORBITAL_POS           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief DeliverySystemInfo Satellite Orbital Position */
#define SYSTEMOBJECT_DSI_PROPID_I_FEC_INNER             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief DeliverySystemInfo Forward Error Correction */
#define SYSTEMOBJECT_DSI_PROPID_I_POLARISATION          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief DeliverySystemInfo Polarisation */
#define SYSTEMOBJECT_DSI_PROPID_I_WEST_EAST             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)     /*!< @brief DeliverySystemInfo West East Flag */
#define SYSTEMOBJECT_DSI_PROPID_I_TS_PACKET_SIZE        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSI, SYSTEMOBJECT_PROP_TYPE_I, 8U)     /*!< @brief DeliverySystemInfo transport packet size (188 for MPEG2 TS) */
#define SYSTEMOBJECT_DSI_NUM_INTEGERS                   (9U)



#define SYSTEMOBJECT_SSI_PROPID_I_LOCKED                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief SignalStatusInfo Lock Status. #SYSTEMOBJECT_SSI_PROPID_I_LOCKED value comes directly from the CDI */
#define SYSTEMOBJECT_SSI_PROPID_I_SIGNAL_STRENGTH       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief SignalStatusInfo Signal Strength  */
#define SYSTEMOBJECT_SSI_PROPID_I_SIGNAL_QUALITY        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief SignalStatusInfo Signal Quality */
#define SYSTEMOBJECT_SSI_PROPID_I_UPDATE_RATE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief SignalStatusInfo Update Rate for this MSO */
#define SYSTEMOBJECT_SSI_PROPID_I_MAX_STRENGTH          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief SignalStatusInfo Signal Quality */
#define SYSTEMOBJECT_SSI_PROPID_I_MIN_STRENGTH          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief SignalStatusInfo Update Rate for this MSO */
#define SYSTEMOBJECT_SSI_PROPID_I_INVERSION             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief SignalStatusInfo I/Q mode */
#define SYSTEMOBJECT_SSI_PROPID_I_CNR_SIGNAL_QUALITY    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)     /*!< @brief SignalStatusInfo CNR signal quality */
#define SYSTEMOBJECT_SSI_PROPID_I_TUNER_MODE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 8U)     /*!< @brief SignalStatusInfo tuner mode */
#define SYSTEMOBJECT_SSI_PROPID_I_MODULATION            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 9U)     /*!< @brief SignalStatusInfo modulation */
#define SYSTEMOBJECT_SSI_PROPID_I_FEC                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 10U)    /*!< @brief SignalStatusInfo Forward Error Correction*/
#define SYSTEMOBJECT_SSI_PROPID_I_CNR_SCALE_FACTOR      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 11U)    /*!< @brief SignalStatusInfo CNR scale factor */
#define SYSTEMOBJECT_SSI_PROPID_I_MAX_JITTER            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 12U)    /*!< @brief SignalStatusInfo Max Jitter */
#define SYSTEMOBJECT_SSI_PROPID_I_DELIVERY_SYSTEM       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 13U)    /*!< @brief SignalStatusInfo Delivery System */
#define SYSTEMOBJECT_SSI_PROPID_I_EXCEPTION             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 14U)    /*!< @brief SignalStatusInfo exception #SYSTEMOBJECT_SSI_PROPID_I_EXCEPTION will contain one of the SYSTEM_EXCEPTION codes */
#define SYSTEMOBJECT_SSI_PROPID_I_TUNER_INSTANCE_ID     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSI, SYSTEMOBJECT_PROP_TYPE_I, 15U)    /*!< @brief SignalStatusInfo Tuner Instance id */
#define SYSTEMOBJECT_SSI_NUM_INTEGERS                   (16U)



#define SYSTEMOBJECT_STI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief SubtitleInfo Type */
#define SYSTEMOBJECT_STI_PROPID_I_ANCILLARY_PAGE_ID     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief SubtitleInfo Ancillary Page ID */
#define SYSTEMOBJECT_STI_PROPID_I_COMPOSITION_PAGE_ID   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief SubtitleInfo Composition Page ID */
#define SYSTEMOBJECT_STI_NUM_INTEGERS                   (3U)

#define SYSTEMOBJECT_STI_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)             /*!< @brief SubtitleTeletextInfo LANG ISO639*/
#define SYSTEMOBJECT_STI_NUM_LANGUAGES                  (1U)



#define SYSTEMOBJECT_DBI_BA_MAX_BYTES                   (128U)                                                               /*!< @brief Max number of bytes for the arrays */

#define SYSTEMOBJECT_DBI_PROPID_I_DATA_BROADCAST_ID     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DBI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief DataBroadcastInfo Data Broadcast ID */
#define SYSTEMOBJECT_DBI_NUM_INTEGERS                   (1U)

#define SYSTEMOBJECT_DBI_PROPID_BA_SELECTOR             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DBI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)    /*!< @brief DataBroadcastInfo Selector. A byte array of max size #SYSTEMOBJECT_DBI_BA_MAX_BYTES */
#define SYSTEMOBJECT_DBI_NUM_BYTE_ARRAYS                (1U)



#define SYSTEMOBJECT_SEI_PROPID_I_START_TIME            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief ServiceEventInfo Event start time */
#define SYSTEMOBJECT_SEI_PROPID_I_DURATION              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief ServiceEventInfo Event duration */
#define SYSTEMOBJECT_SEI_PROPID_I_STATE                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief ServiceEventInfo Event state */
#define SYSTEMOBJECT_SEI_PROPID_I_RATING                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief ServiceEventInfo Event rating value */
#define SYSTEMOBJECT_SEI_PROPID_I_CGMSA_BITS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 4U)   /*!< @brief ServiceEventInfo CGMSA bits */
#define SYSTEMOBJECT_SEI_PROPID_I_INDEX_POSITION        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 5U)   /*!< @brief Index Position Info */
#define SYSTEMOBJECT_SEI_PROPID_I_STREAMING_TYPE        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 6U)   /*!< @brief Streaming type */
#define SYSTEMOBJECT_SEI_PROPID_I_DRM_BITS              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 7U)   /*!< @brief ServiceEventInfo DRM bits */
#define SYSTEMOBJECT_SEI_PROPID_I_DRM_VALIDITY_DURATION_IN_HOURS               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 8U)   /*!< @brief ServiceEventInfo DRM bits validity duration in hours */
#define SYSTEMOBJECT_SEI_PROPID_I_ADULT_FLAG            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 9U)   /*!< @brief ServiceEventInfo Adult flag */
#define SYSTEMOBJECT_SEI_PROPID_I_PPV_FLAG              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_I, 10U)  /*!< @brief ServiceEventInfo Pay Per View flags */
#define SYSTEMOBJECT_SEI_NUM_INTEGERS                   (11U)

#define SYSTEMOBJECT_SEI_PROPID_LOCATOR_EVENT           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_LOCATOR, 0U)   /*!< @brief ServiceEventInfo Event locator */
#define SYSTEMOBJECT_SEI_PROPID_LOCATOR_ORIGINAL_EVENT  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SEI, SYSTEMOBJECT_PROP_TYPE_LOCATOR, 1U)   /*!< @brief ServiceEventInfo Original Event locator */

#define SYSTEMOBJECT_SEI_NUM_LOCATORS                   (2U)



#define SYSTEMOBJECT_SPI_PROPID_I_SPEED                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SPI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief SpeedPositionInfo Speed */
#define SYSTEMOBJECT_SPI_PROPID_I_POSITION              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SPI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief SpeedPositionInfo Position */
#define SYSTEMOBJECT_SPI_PROPID_I_RESPONSE_TYPE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SPI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief SpeedPositionInfo response type. see systemobject_spi.h */
#define SYSTEMOBJECT_SPI_PROPID_I_POSITION_REF_POINT    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SPI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief SpeedPositionInfo Position reference point. see systemobject_spi.h */
#define SYSTEMOBJECT_SPI_NUM_INTEGERS                   (4U)



#define SYSTEMOBJECT_VSI_PROPID_I_STATUS                              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief VideoStatusInfo Status */
#define SYSTEMOBJECT_VSI_PROPID_I_HORIZ_RESOLUTION                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief VideoStatusInfo Horizontal resolution */
#define SYSTEMOBJECT_VSI_PROPID_I_VERT_RESOLUTION                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief VideoStatusInfo Vertical resolution */
#define SYSTEMOBJECT_VSI_PROPID_I_ASPECT_RATIO                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @deprecated VideoStatusInfo Aspect ratio, refer the properties
                                                                                                                                                           SYSTEMOBJECT_VSI_PROPID_I_DISPLAY_ASPECT_RATIO_NUMERATOR,
                                                                                                                                                           SYSTEMOBJECT_VSI_PROPID_I_DISPLAY_ASPECT_RATIO_DENOMINATOR */
#define SYSTEMOBJECT_VSI_PROPID_I_FRAME_RATE                          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief VideoStatusInfo Frame rate.

    #SYSTEMOBJECT_VSI_PROPID_I_HORIZ_RESOLUTION,
    #SYSTEMOBJECT_VSI_PROPID_I_VERT_RESOLUTION,
    #SYSTEMOBJECT_VSI_PROPID_I_ASPECT_RATIO,
    #SYSTEMOBJECT_VSI_PROPID_I_FRAME_RATE:

    These values come directly from the video decoder
    device and depend on the decoder version in use.
    They are copied from the corresponding parameters
    in the CDI defined VideoParameters type (for VIDEO_DECODER_CAP_V0)
    and the VideoParametersEx type (for VIDEO_DECODER_CAP_V1).
    The aspect ratio is the display aspect ratio (DAR). */

#define SYSTEMOBJECT_VSI_PROPID_I_COMPONENT_ID                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief VideoStatusInfo Component ID. Video stream component id from the video ESI object */
#define SYSTEMOBJECT_VSI_PROPID_I_SOURCE_HANDLE                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief VideoStatusInfo source handle for rendering the video source via graphics vp */
#define SYSTEMOBJECT_VSI_PROPID_I_SCAN_TYPE                           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)     /*!< @brief VideoStatusInfo Scan type*/
#define SYSTEMOBJECT_VSI_PROPID_I_DISPLAY_ASPECT_RATIO_NUMERATOR      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 8U)     /*!< @brief VideoStatusInfo display aspect ratio (DAR) numerator */
#define SYSTEMOBJECT_VSI_PROPID_I_DISPLAY_ASPECT_RATIO_DENOMINATOR    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VSI, SYSTEMOBJECT_PROP_TYPE_I, 9U)     /*!< @brief VideoStatusInfo display aspect ratio (DAR) denominator */
#define SYSTEMOBJECT_VSI_NUM_INTEGERS                                 (10U)


#define SYSTEMOBJECT_ASI_PROPID_I_STATUS                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ASI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief AudioStatusInfo Status */
#define SYSTEMOBJECT_ASI_PROPID_I_COMPONENT_ID          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ASI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief AudioStatusInfo Component ID */
#define SYSTEMOBJECT_ASI_PROPID_I_SOURCE_HANDLE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ASI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief AudioStatusInfo source handle for rendering the audio source via mixer port */
#define SYSTEMOBJECT_ASI_NUM_INTEGERS                   (3U)



#define SYSTEMOBJECT_CACI_BA_MAX_BYTES                  (256U)                                                               /*!< @brief Max number of bytes for the CACI byte array */

#define SYSTEMOBJECT_CACI_PROPID_I_ECMTPID              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CACI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CAControlInfo ECM Tpid */
#define SYSTEMOBJECT_CACI_PROPID_I_CASID                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CACI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief CAControlInfo CAS Id */
#define SYSTEMOBJECT_CACI_NUM_INTEGERS                  (2U)

#define SYSTEMOBJECT_CACI_PROPID_BA_DATA                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CACI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief CAControlInfo Data - Max number of bytes is #SYSTEMOBJECT_DBI_BA_MAX_BYTES */
#define SYSTEMOBJECT_CACI_NUM_BYTE_ARRAYS               (1U)


#define SYSTEMOBJECT_CASI_PROPID_I_CA_PROVIDER_ID       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CASI, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief CAStatusInfo CA Provider ID */
#define SYSTEMOBJECT_CASI_PROPID_I_INTERMEDIATE_ERROR   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CASI, SYSTEMOBJECT_PROP_TYPE_I, 1U)      /*!< @brief CAStatusInfo Intermediate Error */
#define SYSTEMOBJECT_CASI_NUM_INTEGERS                  (2U)


#define SYSTEMOBJECT_VRSI_PROPID_I_JOB_STATE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VRSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief ViewingRecordingStatusInfo Job state */
#define SYSTEMOBJECT_VRSI_PROPID_I_JOB_TYPE             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VRSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief ViewingRecordingStatusInfo Job type */
#define SYSTEMOBJECT_VRSI_PROPID_I_RMF_HANDLE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VRSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)  /*!< @brief ViewingRecordingStatusInfo RMF handle */
#define SYSTEMOBJECT_VRSI_PROPID_I_EXCEPTION            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_VRSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)  /*!< @brief ViewingRecordingStatusInfo Exception code. #SYSTEMOBJECT_VRSI_PROPID_I_EXCEPTION will contain one of the SYSTEM_EXCEPTION codes */

#define SYSTEMOBJECT_VRSI_NUM_INTEGERS                  (4U)



#define SYSTEMOBJECT_ISO_PROPID_I_AUDIO_TYPE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ISO, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief ISO639 Audio Type */
#define SYSTEMOBJECT_ISO_NUM_INTEGERS                   (1U)
#define SYSTEMOBJECT_ISO_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ISO, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)  /*!< @brief ISO639 ISO 639 Language descriptor */
#define SYSTEMOBJECT_ISO_NUM_LANGUAGES                  (1U)



#define SYSTEMOBJECT_CAEI_PROPID_I_COMPONENT_ID                               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief CAEntitlementInfo Component ID */
#define SYSTEMOBJECT_CAEI_PROPID_I_EVENTMODE                                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief CAEntitlementInfo Event Mode */
#define SYSTEMOBJECT_CAEI_PROPID_I_EVENTTYPE                                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief CAEntitlementInfo Event Type */
#define SYSTEMOBJECT_CAEI_PROPID_I_CA_CONDITION_ID                            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief CAEntitlementInfo CA Condition ID */
#define SYSTEMOBJECT_CAEI_PROPID_I_STREAMSTATUS                               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 4U)   /*!< @brief CAEntitlementInfo Stream Status */
#define SYSTEMOBJECT_CAEI_PROPID_I_CCI_BITS                                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 5U)   /*!< @brief CAEntitlementInfo Copy Control Information bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_MACROVISION_BITS                           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 6U)   /*!< @brief CAEntitlementInfo Macrovision bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_HDCP_BITS                                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 7U)   /*!< @brief CAEntitlementInfo HDCP bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_CGMS_A_BITS                                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 8U)   /*!< @brief CAEntitlementInfo CGMS-A bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_RESPONSE_COOKIE_TYPE                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 9U)   /*!< @brief CAEntitlementInfo Response Cookie bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_TRICK_MODE_FFWD_PERMISSIONS                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 10U)  /*!< @brief CAEntitlementInfo Fast Forward trick mode permissions bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_TRICK_MODE_SKIP_FWD_PERMISSIONS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 11U)  /*!< @brief CAEntitlementInfo Skip Forward permissions bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_APS_BITS                                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 12U)  /*!< @brief CAEntitlementInfo APS bits */
#define SYSTEMOBJECT_CAEI_PROPID_I_RECORDED_CONTENT_EXPIRATION_FULL_DATE      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 13U)  /*!< @brief CAEntitlementInfo Recorded content expiration date format */
#define SYSTEMOBJECT_CAEI_PROPID_I_IMAGE_CONSTRAINT_TOKEN                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 14U)  /*!< @brief CAEntitlementInfo Image constraint restrictions.If set to TRUE, HD analogue output image should be constraint to SD resolution */
#define SYSTEMOBJECT_CAEI_PROPID_I_DIGITAL_ONLY_TOKEN                         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 15U)  /*!< @brief CAEntitlementInfo Digital output. If set to TRUE, only digital output is allowed, analogue output will be blocked */
#define SYSTEMOBJECT_CAEI_PROPID_I_RECORDED_CONTENT_EXPIRATION_RELATIVE_DATE  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 16U)  /*!< @brief CAEntitlementInfo Recorded content expiration relative format */
#define SYSTEMOBJECT_CAEI_PROPID_I_RECORD_CONTROL_TYPE                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAEI, SYSTEMOBJECT_PROP_TYPE_I, 17U)  /*!< @brief CAEntitlementInfo Recording control information type */
#define SYSTEMOBJECT_CAEI_NUM_INTEGERS                                        (18U)



#define SYSTEMOBJECT_CPI_PROPID_I_CCI_BITS              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CPI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief CopyProtectionInfo CCI Bits  */
#define SYSTEMOBJECT_CPI_PROPID_I_MACROVISION_BITS      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CPI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief CopyProtectionInfo Macrovision Bits */
#define SYSTEMOBJECT_CPI_PROPID_I_HDCP_BITS             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CPI, SYSTEMOBJECT_PROP_TYPE_I, 2U)  /*!< @brief CopyProtectionInfo HDCP Bits  */
#define SYSTEMOBJECT_CPI_NUM_INTEGERS                   (3U)



#define SYSTEMOBJECT_CAMI_BA_MAX_BYTES                  (256U)                                                               /*!< @brief Max number of bytes for the CAMI byte array */

#define SYSTEMOBJECT_CAMI_PROPID_I_EMMTPID              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAMI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CAManagementInfo EMM Tpid */
#define SYSTEMOBJECT_CAMI_PROPID_I_CASID                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAMI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief CAManagementInfo CAS Id */
#define SYSTEMOBJECT_CAMI_NUM_INTEGERS                  (2U)

#define SYSTEMOBJECT_CAMI_PROPID_BA_DATA                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAMI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief CAManagementInfo Data - Max number of bytes is #SYSTEMOBJECT_CAMI_BA_MAX_BYTES */
#define SYSTEMOBJECT_CAMI_NUM_BYTE_ARRAYS               (1U)



#define SYSTEMOBJECT_NSI_PROPID_I_STATUS_TYPE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_NSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief Status Type */
#define SYSTEMOBJECT_NSI_PROPID_I_SOURCE_PORT           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_NSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief Source Port */
#define SYSTEMOBJECT_NSI_NUM_INTEGERS                   (2U)

#define SYSTEMOBJECT_NSI_PROPID_S_SOURCE_IP_ADDRESS     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_NSI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief Source IP Address */
#define SYSTEMOBJECT_NSI_NUM_STRINGS                    (1U)




#define SYSTEMOBJECT_AVI_PROPID_I_NUM_FRAMES            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_AVI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief AdvanceFramesInfo num frames to advance, negative value for reverse direction */
#define SYSTEMOBJECT_AVI_NUM_INTEGERS                   (1U)



#define SYSTEMOBJECT_EOCI_PROPID_I_TYPE                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_EOCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief EdgeOfContentInfo edge of content type (EOF/BOF) see systemobject_eoci.h */
#define SYSTEMOBJECT_EOCI_NUM_INTEGERS                  (1U)



#define SYSTEMOBJECT_TTI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief TeletextInfo Type */
#define SYSTEMOBJECT_TTI_PROPID_I_MAGAZINE_NUMBER       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief TeletextInfo Magazine Number */
#define SYSTEMOBJECT_TTI_PROPID_I_PAGE_NUMBER           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief TeletextInfo Page Number */
#define SYSTEMOBJECT_TTI_NUM_INTEGERS                   (3U)

#define SYSTEMOBJECT_TTI_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)  /*!< @brief TeletextInfo LANG ISO639*/
#define SYSTEMOBJECT_TTI_NUM_LANGUAGES                  (1U)



#define SYSTEMOBJECT_CCI_PROPID_I_FLAGS                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CarouselControl Flags */
#define SYSTEMOBJECT_CCI_PROPID_I_COMPONENT_ID          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief Carousel Component ID */
#define SYSTEMOBJECT_CCI_NUM_INTEGERS                   (2U)



#define SYSTEMOBJECT_DVBCSI_PROPID_I_COMPONENT_ID       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DVBCSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DVBCarouselStatus Component ID */
#define SYSTEMOBJECT_DVBCSI_PROPID_I_STATUS             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DVBCSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief DVBCarouselStatus Status */
#define SYSTEMOBJECT_DVBCSI_NUM_INTEGERS                (2U)

#define SYSTEMOBJECT_DVBCSI_PROPID_S_PATH               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DVBCSI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U) /*!< @brief DVBCarouselStatus Path */
#define SYSTEMOBJECT_DVBCSI_NUM_STRINGS                 (1U)


#define SYSTEMOBJECT_CARI_PROPID_I_CORRUPTION_BYTE             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CARI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CARecordInfo Corruption Byte */
#define SYSTEMOBJECT_CARI_PROPID_I_CORRUPTION_STARTBYTEPOS     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CARI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief CARecordInfo Corruption Starting Byte Position */
#define SYSTEMOBJECT_CARI_NUM_INTEGERS                         (2U)

#define SYSTEMOBJECT_CARI_IA_ADDITIONALTPIDS_MAX               (32U)     /*!< @brief Max number of TPIDS for the CARI integer array */

#define SYSTEMOBJECT_CARI_PROPID_IA_ADDITIONALTPIDS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CARI, SYSTEMOBJECT_PROP_TYPE_IA, 0U)  /*!< @brief CARecordInfo Additional CA TPID's - Max number of TPIDS is #SYSTEMOBJECT_CARI_IA_ADDITIONALTPIDS_MAX */
#define SYSTEMOBJECT_CARI_PROPID_IA_ADDITIONALTPIDS_FLAGS      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CARI, SYSTEMOBJECT_PROP_TYPE_IA, 1U)  /*!< @brief CARecordInfo Additional CA TPID's flags. Maximum length of this field
                                                                                                                                                  is defined by #SYSTEMOBJECT_CARI_IA_ADDITIONALTPIDS_MAX */
#define SYSTEMOBJECT_CARI_NUM_INTEGER_ARRAYS                   (2U)



#define SYSTEMOBJECT_SFSI_PROPID_I_START_FREQUENCY      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief FrequentialScanInfo Start Frequency */
#define SYSTEMOBJECT_SFSI_PROPID_I_END_FREQUENCY        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief FrequentialScanInfo End Frequency */
#define SYSTEMOBJECT_SFSI_PROPID_I_STEP_SIZE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief FrequentialScanInfo Step Size */
#define SYSTEMOBJECT_SFSI_PROPID_I_MODULATION           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief FrequentialScanInfo Modulation */
#define SYSTEMOBJECT_SFSI_PROPID_I_FEC                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief FrequentialScanInfo FEC */
#define SYSTEMOBJECT_SFSI_PROPID_I_POLARISATION         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)    /*!< @brief FrequentialScanInfo Polarisation */
#define SYSTEMOBJECT_SFSI_PROPID_I_ORBITAL_POS          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)    /*!< @brief FrequentialScanInfo Satellite Orbital Position */
#define SYSTEMOBJECT_SFSI_PROPID_I_WEST_EAST            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)    /*!< @brief FrequentialScanInfo West East Flag */
#define SYSTEMOBJECT_SFSI_NUM_INTEGERS                  (8U)

#define SYSTEMOBJECT_SFSI_IA_SYMBOL_RATES_MAX           (16U)

#define SYSTEMOBJECT_SFSI_PROPID_IA_SYMBOL_RATE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SFSI, SYSTEMOBJECT_PROP_TYPE_IA, 0U)    /*!< @brief PresentationControlInfo Flags */
#define SYSTEMOBJECT_SFSI_NUM_INTEGER_ARRAYS            (1U)



#define SYSTEMOBJECT_SDSI_PROPID_I_FREQUENCY            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief DVBSDeliverySystemInfo Frequency  */
#define SYSTEMOBJECT_SDSI_PROPID_I_MODULATION           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief DVBSDeliverySystemInfo Modulation type */
#define SYSTEMOBJECT_SDSI_PROPID_I_SYMBOL_RATE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief DVBSDeliverySystemInfo Symbol Rate  */
#define SYSTEMOBJECT_SDSI_PROPID_I_ORBITAL_POS          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief DVBSDeliverySystemInfo Satellite Orbital Position */
#define SYSTEMOBJECT_SDSI_PROPID_I_FEC_INNER            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief DVBSDeliverySystemInfo Forward Error Correction */
#define SYSTEMOBJECT_SDSI_PROPID_I_POLARISATION         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief DVBSDeliverySystemInfo Polarisation */
#define SYSTEMOBJECT_SDSI_PROPID_I_WEST_EAST            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief DVBSDeliverySystemInfo West East Flag */
#define SYSTEMOBJECT_SDSI_NUM_INTEGERS                  (7U)



#define SYSTEMOBJECT_S2DSI_PROPID_I_FREQUENCY           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief DVBS2DeliverySystemInfo Frequency  */
#define SYSTEMOBJECT_S2DSI_PROPID_I_MODULATION          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief DVBS2DeliverySystemInfo Modulation type */
#define SYSTEMOBJECT_S2DSI_PROPID_I_SYMBOL_RATE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief DVBS2DeliverySystemInfo Symbol Rate  */
#define SYSTEMOBJECT_S2DSI_PROPID_I_ORBITAL_POS         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief DVBS2DeliverySystemInfo Satellite Orbital Position */
#define SYSTEMOBJECT_S2DSI_PROPID_I_FEC_INNER           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief DVBS2DeliverySystemInfo Forward Error Correction */
#define SYSTEMOBJECT_S2DSI_PROPID_I_POLARISATION        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief DVBS2DeliverySystemInfo Polarisation */
#define SYSTEMOBJECT_S2DSI_PROPID_I_WEST_EAST           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief DVBS2DeliverySystemInfo West East Flag */
#define SYSTEMOBJECT_S2DSI_PROPID_I_INVERSION           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)     /*!< @brief DVBS2DeliverySystemInfo Spectrum inversion setting */
#define SYSTEMOBJECT_S2DSI_PROPID_I_ROLLOFF             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2DSI, SYSTEMOBJECT_PROP_TYPE_I, 8U)     /*!< @brief DVBS2DeliverySystemInfo Roll off alpha factor */
#define SYSTEMOBJECT_S2DSI_NUM_INTEGERS                 (9U)



#define SYSTEMOBJECT_CAVI_BA_MAX_BYTES                  (512U)                                                              /*!< @brief Max number of bytes for the CAVI byte array #SYSTEMOBJECT_CAVI_PROPID_BA_DATA */

#define SYSTEMOBJECT_CAVI_PROPID_BA_DATA                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAVI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)  /*!< @brief CAVGCInfo Data */
#define SYSTEMOBJECT_CAVI_NUM_BYTE_ARRAYS               (1U)



#define SYSTEMOBJECT_CDSI_PROPID_I_FREQUENCY            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief CableDeliverySystemInfo Frequency */
#define SYSTEMOBJECT_CDSI_PROPID_I_MODULATION           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief CableDeliverySystemInfo Modulation */
#define SYSTEMOBJECT_CDSI_PROPID_I_SYMBOL_RATE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief CableDeliverySystemInfo Symbol Rate */
#define SYSTEMOBJECT_CDSI_PROPID_I_INVERSION            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief CableDeliverySystemInfo Inversion */
#define SYSTEMOBJECT_CDSI_PROPID_I_EXCEPTION            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)   /*!< @brief CableDeliverySystemInfo Reason #SYSTEMOBJECT_CDSI_PROPID_I_EXCEPTION will contain one of the SYSTEM_EXCEPTION codes */
#define SYSTEMOBJECT_CDSI_NUM_INTEGERS                  (5U)



#define SYSTEMOBJECT_CFSI_PROPID_I_MODULATION           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CFSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief CableFrequentialScanInfo Modulation */
#define SYSTEMOBJECT_CFSI_PROPID_I_START_FREQUENCY      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CFSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief CableFrequentialScanInfo Start Frequency */
#define SYSTEMOBJECT_CFSI_PROPID_I_END_FREQUENCY        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CFSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief CableFrequentialScanInfo End Frequency */
#define SYSTEMOBJECT_CFSI_PROPID_I_STEP_SIZE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CFSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief CableFrequentialScanInfo Step Size */
#define SYSTEMOBJECT_CFSI_NUM_INTEGERS                  (4U)

#define SYSTEMOBJECT_CFSI_IA_SYMBOL_RATES_MAX           (16U)
#define SYSTEMOBJECT_CFSI_PROPID_IA_SYMBOL_RATE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CFSI, SYSTEMOBJECT_PROP_TYPE_IA, 0U)  /*!< @brief CableFrequentialScanInfo Symbol rates */
#define SYSTEMOBJECT_CFSI_NUM_INTEGER_ARRAYS            (1U)



#define SYSTEMOBJECT_OTVCI_PROPID_I_TABLE_ID            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_OTVCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief OpenTvCarouselInfo Table id as defined in the SKY_OpenTV_descriptor */
#define SYSTEMOBJECT_OTVCI_NUM_INTEGERS                 (1U)



#define SYSTEMOBJECT_STSI_PROPID_I_COMPONENT_ID         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief SubtitleStatusInfo Component ID */
#define SYSTEMOBJECT_STSI_PROPID_I_STATUS               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief SubtitleStatusInfo Status */
#define SYSTEMOBJECT_STSI_PROPID_I_SUBTITLE_HANDLE      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_STSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief SubtitleStatusInfo Subtitle handle */
#define SYSTEMOBJECT_STSI_NUM_INTEGERS                  (3U)



#define SYSTEMOBJECT_OTVCSI_PROPID_I_COMPONENT_ID       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_OTVCSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief OTVCarouselStatus Component ID */
#define SYSTEMOBJECT_OTVCSI_PROPID_I_STATUS             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_OTVCSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief OTVCarouselStatus Status */
#define SYSTEMOBJECT_OTVCSI_PROPID_I_TRACK_HANDLE       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_OTVCSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief OTVCarouselStatus Track handle */
#define SYSTEMOBJECT_OTVCSI_NUM_INTEGERS                (3U)



#define SYSTEMOBJECT_MSSI_PROPID_I_TYPE                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief MediaStreamingStatusInfo Type */
#define SYSTEMOBJECT_MSSI_PROPID_I_REASON               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)      /*!< @brief MediaStreamingStatusInfo Reason. #SYSTEMOBJECT_MSSI_PROPID_I_REASON will contain one of the SYSTEM_EXCEPTION codes */

#define SYSTEMOBJECT_MSSI_NUM_INTEGERS                  (2U)


#define SYSTEMOBJECT_TTSI_PROPID_I_STATUS               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief TeletextStatusInfo Status */
#define SYSTEMOBJECT_TTSI_PROPID_I_COMPONENT_ID         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)      /*!< @brief TeletextStatusInfo Elementary stream ID */
#define SYSTEMOBJECT_TTSI_PROPID_I_STREAM_HANDLE        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TTSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)      /*!< @brief TeletextStatusInfo Stream handle */

#define SYSTEMOBJECT_TTSI_NUM_INTEGERS                  (3U)


#define SYSTEMOBJECT_CAPI_PROPID_I_RECORDING_TYPE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief CaPlaybackInfo Record type */
#define SYSTEMOBJECT_CAPI_PROPID_I_RECORDING_BASE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_I, 1U)      /*!< @brief CaPlaybackInfo Record base */
#define SYSTEMOBJECT_CAPI_PROPID_I_IS_VOD                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_I, 2U)      /*!< @brief Boolean Property - TRUE if the media connection is used for VOD streaming, FALSE otherwise */
#define SYSTEMOBJECT_CAPI_PROPID_I_PLAYBACK_TYPE             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_I, 3U)      /*!< @brief CaPlaybackInfo Playback type */
#define SYSTEMOBJECT_CAPI_PROPID_I_CONTENT_PROTECTION_TYPE   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_I, 4U)      /*!< @brief CaPlaybackInfo Content Protection type */
#define SYSTEMOBJECT_CAPI_NUM_INTEGERS                       (5U)

#define SYSTEMOBJECT_CAPI_PROPID_BLOB_ASSET_ID               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_BLOB, 0U)   /*!< @brief CaPlaybackInfo Asset ID */
#define SYSTEMOBJECT_CAPI_PROPID_BLOB_HFECM                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_BLOB, 1U)   /*!< @brief CaPlaybackInfo HFECM */
#define SYSTEMOBJECT_CAPI_PROPID_BLOB_SECURITY_TOKEN         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CAPI, SYSTEMOBJECT_PROP_TYPE_BLOB, 2U)   /*!< @brief CaPlaybackInfo Security Token */
#define SYSTEMOBJECT_CAPI_NUM_BLOBS                          (3U)


#define SYSTEMOBJECT_SAI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SAI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief Application Signalling Type */
#define SYSTEMOBJECT_SAI_NUM_INTEGERS                   (1U)

#define SYSTEMOBJECT_SAI_PROPID_LOCATOR_SOURCE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SAI, SYSTEMOBJECT_PROP_TYPE_LOCATOR, 0U)    /*!< @brief Service Application Info Source Locator */
#define SYSTEMOBJECT_SAI_NUM_LOCATORS                  (1U)

#define SYSTEMOBJECT_SAI_PROPID_BA_PAYLOAD              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SAI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief Application Signalling Payload */
#define SYSTEMOBJECT_SAI_NUM_BYTE_ARRAYS                (1U)
#define SYSTEMOBJECT_SAI_BA_MAX_BYTES                   (16384U)


#define SYSTEMOBJECT_TSI_PROPID_I_TRANSPORT_STREAM_ID   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief TransportStreamInfo Transport Stream ID */
#define SYSTEMOBJECT_TSI_PROPID_I_ORIGINAL_NETWORK_ID   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)      /*!< @brief TransportStreamInfo Original Network ID */

#define SYSTEMOBJECT_TSI_NUM_INTEGERS                   (2U)


#define SYSTEMOBJECT_ECI_PROPID_I_STREAM_CONTENT        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ECI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief stream_content field in the component_descriptor */
#define SYSTEMOBJECT_ECI_PROPID_I_TYPE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ECI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief the component_type field in the component_descriptor */
#define SYSTEMOBJECT_ECI_PROPID_I_TAG                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ECI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief component_tag field in the component_descriptor */
#define SYSTEMOBJECT_ECI_NUM_INTEGERS                   (3U)

#define SYSTEMOBJECT_ECI_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ECI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)  /*!< @brief ISO_639_language_code field in the component_descriptor*/
#define SYSTEMOBJECT_ECI_NUM_LANGUAGES                  (1U)

#define SYSTEMOBJECT_ECI_PROPID_S_NAME                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ECI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U) /*!< @brief ISO_639_language_code and text_char[] fields in the component_descriptor */
#define SYSTEMOBJECT_ECI_NUM_STRINGS                    (1U)

#define SYSTEMOBJECT_SCSI_PROPID_I_VIDEO_STREAM_CHANGE_REASON SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief video stream_change_reason field  */
#define SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief audio stream_change_reason field  */
#define SYSTEMOBJECT_SCSI_PROPID_I_VERSION                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief SCSI Version..*/
#define SYSTEMOBJECT_SCSI_PROPID_I_RECORD_PCR_PID             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief SCSI whether PCR PID should be recorded*/
#define SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_OFFSET               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)   /*!< @brief SCSI new audio offset value in millisecs..*/
#define SYSTEMOBJECT_SCSI_PROPID_I_SUBTITLES_OFFSET           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)   /*!< @brief SCSI subtitles offset value(millisecs) */
#define SYSTEMOBJECT_SCSI_PROPID_I_PCR_PID_CHANGE_REASON      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)   /*!< @brief SCSI PCR PID change reason*/
#define SYSTEMOBJECT_SCSI_PROPID_I_DPL_PLAYBACK               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)   /*!< @brief SCSI to signal Dynamic Playlist (DPL) playback */
#define SYSTEMOBJECT_SCSI_NUM_INTEGERS                        (8U)

#define SYSTEMOBJECT_SCSI_IA_COMPONENT_IDS_MAX          (128U)

#define SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SCSI, SYSTEMOBJECT_PROP_TYPE_IA, 0U)   /*!< @brief SCSI selected component ids  */
#define SYSTEMOBJECT_SCSI_NUM_INTERGER_ARRAYS           (1U)

#define SYSTEMOBJECT_S2FSI_PROPID_I_START_FREQUENCY     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DVBS2FrequentialScanInfo Start Frequency */
#define SYSTEMOBJECT_S2FSI_PROPID_I_END_FREQUENCY       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief DVBS2FrequentialScanInfo End Frequency */
#define SYSTEMOBJECT_S2FSI_PROPID_I_STEP_SIZE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief DVBS2FrequentialScanInfo Step Size */
#define SYSTEMOBJECT_S2FSI_PROPID_I_MODULATION          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief DVBS2FrequentialScanInfo Modulation */
#define SYSTEMOBJECT_S2FSI_PROPID_I_FEC                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief DVBS2FrequentialScanInfo FEC */
#define SYSTEMOBJECT_S2FSI_PROPID_I_POLARISATION        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)    /*!< @brief DVBS2FrequentialScanInfo Polarisation */
#define SYSTEMOBJECT_S2FSI_PROPID_I_ORBITAL_POS         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)    /*!< @brief DVBS2FrequentialScanInfo Satellite Orbital Position */
#define SYSTEMOBJECT_S2FSI_PROPID_I_WEST_EAST           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_I, 7U)    /*!< @brief DVBS2FrequentialScanInfo West East Flag */
#define SYSTEMOBJECT_S2FSI_NUM_INTEGERS                 (8U)

#define SYSTEMOBJECT_S2FSI_IA_SYMBOL_RATES_MAX          (16U)

#define SYSTEMOBJECT_S2FSI_PROPID_IA_SYMBOL_RATE        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_S2FSI, SYSTEMOBJECT_PROP_TYPE_IA, 0U)    /*!< @brief PresentationControlInfo Flags */
#define SYSTEMOBJECT_S2FSI_NUM_INTEGER_ARRAYS           (1U)


#define SYSTEMOBJECT_AVCI_PROPID_I_FRAME_PACKING_SEI_PRESENT_FLAG       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_AVCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief AVCI Frame Packing SEI Present flag */
#define SYSTEMOBJECT_AVCI_NUM_INTEGERS                                  (1U)

#define SYSTEMOBJECT_DTTDSI_PROPID_I_FREQUENCY          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief DTTDeliverySystemInfo Frequency  */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_MODULATION         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief DTTDeliverySystemInfo Modulation type */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_CODE_RATE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief DTTDeliverySystemInfo Code Rate  */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_BANDWIDTH          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 3U)     /*!< @brief DTTDeliverySystemInfo Bandwidth */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_HIERARCHY          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 4U)     /*!< @brief DTTDeliverySystemInfo Hierarchy */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_GUARD_INTERVAL     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 5U)     /*!< @brief DTTDeliverySystemInfo Guard Interval */
#define SYSTEMOBJECT_DTTDSI_PROPID_I_TRANSMISSION_MODE  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTTDSI, SYSTEMOBJECT_PROP_TYPE_I, 6U)     /*!< @brief DTTDeliverySystemInfo Transmission Mode */
#define SYSTEMOBJECT_DTTDSI_NUM_INTEGERS                (7U)


#define SYSTEMOBJECT_MHCDBI_BA_MAX_BYTES                (256U)                                                                           /*!< @brief Max number of bytes for the MHCDBI byte array */

#define SYSTEMOBJECT_MHCDBI_PROPID_I_SECTION_SYNTAX     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief MHCDBI Section Syntax */
#define SYSTEMOBJECT_MHCDBI_PROPID_I_USAGE              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief MHCDBI Usage field */
#define SYSTEMOBJECT_MHCDBI_PROPID_I_CONTAINS_ROOT      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief MHCDBI contains root field */
#define SYSTEMOBJECT_MHCDBI_PROPID_I_PVR_FLAGS          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief MHCDBI xtv flags field (also known as pvr flags) */
#define SYSTEMOBJECT_MHCDBI_PROPID_I_TIMEOUT            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief MHCDBI timeout */
#define SYSTEMOBJECT_MHCDBI_NUM_INTEGERS                (5U)

#define SYSTEMOBJECT_MHCDBI_PROPID_BA_SIGNALLING_BYTES  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCDBI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief MHCDBI Data bytes - Max number of bytes is #SYSTEMOBJECT_MHCDBI_BA_MAX_BYTES */
#define SYSTEMOBJECT_MHCDBI_NUM_BYTE_ARRAYS             (1U)

#define SYSTEMOBJECT_MHCCI_PROPID_I_COMPONENT_ID        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief MH Carousel Control Info Component ID */
#define SYSTEMOBJECT_MHCCI_PROPID_I_FLAGS               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief MH Carousel Control Info Flags */
#define SYSTEMOBJECT_MHCCI_NUM_INTEGERS                 (2U)

#define SYSTEMOBJECT_MHCCI_PROPID_S_APPNAME                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCCI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief MH Carousel Control Info Application name */
#define SYSTEMOBJECT_MHCCI_PROPID_S_APP_MONITORED_MODULE_NAME     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCCI, SYSTEMOBJECT_PROP_TYPE_STRING, 1U)   /*!< @brief MH Carousel Control Info name of the module whose presence or absence is indicated in the MHCSI object*/
#define SYSTEMOBJECT_MHCCI_NUM_STRINGS                            (2U)


#define SYSTEMOBJECT_MHCSI_BA_MAX_BYTES                           (256U)                                                                              /*!< @brief Max number of bytes for MHCSI byte array */

#define SYSTEMOBJECT_MHCSI_PROPID_I_COMPONENT_ID                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)        /*!< @brief MH CarouselStatusInfo Component ID */
#define SYSTEMOBJECT_MHCSI_PROPID_I_STATUS                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)        /*!< @brief MH CarouselStatusInfo Status */
#define SYSTEMOBJECT_MHCSI_PROPID_I_APP_MONITORING_MOD_PRESENT    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)        /*!< @brief MH CarouselStatusInfo module whose presence is to be monitored for application */
#define SYSTEMOBJECT_MHCSI_NUM_INTEGERS                           (3U)

#define SYSTEMOBJECT_MHCSI_PROPID_S_APPNAME                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCSI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief MHCarouselStatusInfo Application name */
#define SYSTEMOBJECT_MHCSI_NUM_STRINGS                            (1U)

#define SYSTEMOBJECT_MHCSI_PROPID_BA_MOUNTPT                      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MHCSI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)       /*!< @brief MH CarouselStatusInfo mount point where the directory is created for MHC application*/
#define SYSTEMOBJECT_MHCSI_NUM_BYTE_ARRAYS                        (1U)


#define SYSTEMOBJECT_PPI_PROPID_I_BLOCK_TYPE                      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PPI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief PinPeriodInfo block type.*/
#define SYSTEMOBJECT_PPI_PROPID_I_START_TIME                      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PPI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief PinPeriodInfo Event start time in seconds from midnight.*/
#define SYSTEMOBJECT_PPI_PROPID_I_END_TIME                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PPI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief PinPeriodInfo Event end time in seconds from midnight.*/
#define SYSTEMOBJECT_PPI_PROPID_I_FLAGS                           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PPI, SYSTEMOBJECT_PROP_TYPE_I, 3U)   /*!< @brief PinPeriodInfo flags */
#define SYSTEMOBJECT_PPI_NUM_INTEGERS                             (4U)

#define SYSTEMOBJECT_DSCI_PROPID_I_PROGID                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief Data Service Component Info, Program ID of the data service */
#define SYSTEMOBJECT_DSCI_PROPID_I_VERSION                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief Data Service Component Info, Version number of its PMT */
#define SYSTEMOBJECT_DSCI_PROPID_I_SERVICE_STATUS         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DSCI, SYSTEMOBJECT_PROP_TYPE_I, 2U)     /*!< @brief Data Service Component Info, Service Status */
#define SYSTEMOBJECT_DSCI_NUM_INTEGERS                    (3U)


#define SYSTEMOBJECT_DRMI_PROPID_I_DRM_LINK_TYPE                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DRMI drm link type */
#define SYSTEMOBJECT_DRMI_PROPID_I_CA_LICENSE_SIZE                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief DRMI CA License size */
#define SYSTEMOBJECT_DRMI_PROPID_I_DRM_LICENSE_SIZE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief DRMI DRM License size */
#define SYSTEMOBJECT_DRMI_PROPID_I_BLOB_LICENSE_SIZE                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief DRMI License Token size */
#define SYSTEMOBJECT_DRMI_PROPID_I_USAGE                             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief DRMI Usage field */
#define SYSTEMOBJECT_DRMI_PROPID_DRM_SOURCE_ENCRYPTION               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 5U)   /*!< @brief DRMI Source Encryption */
#define SYSTEMOBJECT_DRMI_PROPID_DRM_TARGET_ENCRYPTION               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 6U)   /*!< @brief DRMI Target Encryption */
#define SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_SIZE    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 7U)   /*!< @brief DRMI Secure session identifier size*/
#define SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_TYPE    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 8U)   /*!< @brief DRMI Secure session identifier type*/
#define SYSTEMOBJECT_DRMI_PROPID_I_PROVIDER_ID                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_I, 9U)   /*!< @brief DRMI Provider Id*/
#define SYSTEMOBJECT_DRMI_NUM_INTEGERS                               (10U)

#define SYSTEMOBJECT_DRMI_BA_DEVICE_ID_MAX_BYTES          (17U)                                                                           /*!< @brief Max number of bytes for the device_id byte array */
#define SYSTEMOBJECT_DRMI_BA_EVENT_ID_MAX_BYTES           (52U)                                                                           /*!< @brief Max number of bytes for the event_id byte array */
#define SYSTEMOBJECT_DRMI_BA_HFECM_MAX_BYTES              (293U)                                                                          /*!< @brief Max number of bytes for the DRMI HFEMC byte array #SYSTEMOBJECT_DRMI_PROPID_BA_HFECM */

#define SYSTEMOBJECT_DRMI_PROPID_BA_DEVICE_ID             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)    /*!< @brief DRMI - Max number of bytes is #SYSTEMOBJECT_DRMI_BA_DEVICE_ID_MAX_BYTES */
#define SYSTEMOBJECT_DRMI_PROPID_BA_EVENT_ID              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BA, 1U)    /*!< @brief DRMI - Max number of bytes is #SYSTEMOBJECT_DRMI_BA_EVENT_ID_MAX_BYTES */
#define SYSTEMOBJECT_DRMI_PROPID_BA_HFECM                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BA, 2U)    /*!< @brief DRMI - Max number of bytes is #SYSTEMOBJECT_DRMI_BA_HFECM_MAX_BYTES */
#define SYSTEMOBJECT_DRMI_NUM_BYTE_ARRAYS                 (3U)

#define SYSTEMOBJECT_DRMI_PROPID_CA_BLOB_LICENSE                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BLOB, 0U)   /*!< @brief DRMI CA-License */
#define SYSTEMOBJECT_DRMI_PROPID_DRM_BLOB_LICENSE                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BLOB, 1U)   /*!< @brief DRMI DRM-License */
#define SYSTEMOBJECT_DRMI_PROPID_BLOB_LICENSE                      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BLOB, 2U)   /*!< @brief DRMI License Token*/
#define SYSTEMOBJECT_DRMI_PROPID_BLOB_SECURE_SESSION_IDENTIFIER    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMI, SYSTEMOBJECT_PROP_TYPE_BLOB, 3U)   /*!< @brief DRMI Secure Session Identifier*/
#define SYSTEMOBJECT_DRMI_NUM_BLOBS                               (4U)

#define SYSTEMOBJECT_DRMSI_PROPID_I_LICENSE_SIZE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DRMSI License size */
#define SYSTEMOBJECT_DRMSI_PROPID_I_DRM_STATUS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief DRMSI drm Status */
#define SYSTEMOBJECT_DRMSI_PROPID_I_NO_ENCRYPTION_FLAG    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief DRMSI no encryption flag */

#define SYSTEMOBJECT_DRMSI_NUM_INTEGERS                   (3U)

#define SYSTEMOBJECT_DRMSI_PROPID_BLOB_LICENSE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMSI, SYSTEMOBJECT_PROP_TYPE_BLOB, 0U)      /*!< @brief DRMSI License. A byte array */
#define SYSTEMOBJECT_DRMSI_NUM_BLOBS                      (1U)


#define SYSTEMOBJECT_MSTI_PROPID_I_HEARING_TYPE           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSTI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief MediaSubtitleInfo hearing type */
#define SYSTEMOBJECT_MSTI_NUM_INTEGERS                    (1U)

#define SYSTEMOBJECT_MSTI_PROPID_LANG_ISO639              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSTI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)             /*!< @brief MediaSubtitleInfo LANG ISO639*/
#define SYSTEMOBJECT_MSTI_NUM_LANGUAGES                   (1U)

#define SYSTEMOBJECT_MESI_PROPID_I_COMPONENT_ID         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MESI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief Media Elementary Stream Info Component ID */
#define SYSTEMOBJECT_MESI_PROPID_I_STREAM_TYPE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MESI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief Media Elementary Stream Info Stream type */
#define SYSTEMOBJECT_MESI_NUM_INTEGERS                  (2U)

#define SYSTEMOBJECT_MESI_PROPID_LANG_ISO639            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MESI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)  /*!< @brief Media Elementary Stream Info LANG ISO639 */
#define SYSTEMOBJECT_MESI_NUM_LANGUAGES                 (1U)


#define SYSTEMOBJECT_MSCI_PROPID_I_VERSION              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)     /*!< @brief Media Stream Components Info Version */
#define SYSTEMOBJECT_MSCI_PROPID_I_TRICK_MODE_FLAGS     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)     /*!< @brief Media Stream Components Info trick mode flags */
#define SYSTEMOBJECT_MSCI_NUM_INTEGERS                  (2U)


#define SYSTEMOBJECT_PSI_PROPID_BA_PAT                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PSI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)        /*!< @brief PAT Info */
#define SYSTEMOBJECT_PSI_PROPID_BA_PMT                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PSI, SYSTEMOBJECT_PROP_TYPE_BA, 1U)        /*!< @brief PMT Info */
#define SYSTEMOBJECT_PSI_NUM_BYTE_ARRAYS                (2U)

#define SYSTEMOBJECT_PSI_BA_MAX_BYTES                   (1024U)                                                                            /*!< @brief Max number of bytes for the PSI byte array */


#define SYSTEMOBJECT_PRMT_IA_PIDS_MAX                   (64U)                                                                              /*!< @brief Max number of PIDS for the PRMT integer array*/

#define SYSTEMOBJECT_PRMT_PROPID_IA_PIDS                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PRMT, SYSTEMOBJECT_PROP_TYPE_IA, 0U)       /*!< @brief PID remapping table - Max number of PIDS is #SYSTEMOBJECT_PRMT_IA_PIDS_MAX */
#define SYSTEMOBJECT_PRMT_NUM_INTEGER_ARRAYS            (1U)


#define SYSTEMOBJECT_PCMI_PROPID_I_SAMPLE_RATE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PCMI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief PCM Info PCM sample rate */
#define SYSTEMOBJECT_PCMI_PROPID_I_SAMPLE_SIZE          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PCMI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief PCM Info PCM sample size */
#define SYSTEMOBJECT_PCMI_PROPID_I_FLAGS                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_PCMI, SYSTEMOBJECT_PROP_TYPE_I, 2U)   /*!< @brief PCM Info PCM flags */
#define SYSTEMOBJECT_PCMI_NUM_INTEGERS                  (3U)

#define SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DTI, SYSTEMOBJECT_PROP_TYPE_I, 0U) /*!< @brief the media connection display target */
#define SYSTEMOBJECT_DTI_NUM_INTEGERS                    (1U)

#define SYSTEMOBJECT_KAI_PROPID_I_KEEP_ALIVE_TYPE       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_KAI, SYSTEMOBJECT_PROP_TYPE_I, 0U) /*!< @brief Keep alive event type*/
#define SYSTEMOBJECT_KAI_NUM_INTEGERS                    (1U)

#define SYSTEMOBJECT_SMI_PROPID_I_MESSAGE_ID            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SMI, SYSTEMOBJECT_PROP_TYPE_I, 0U) /*!< @brief the ID of the message */
#define SYSTEMOBJECT_SMI_PROPID_I_SHOW_FLAG             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SMI, SYSTEMOBJECT_PROP_TYPE_I, 1U) /*!< @brief the Show required flag */
#define SYSTEMOBJECT_SMI_NUM_INTEGERS                    (2U)

#define SYSTEMOBJECT_ABRDSI_BA_MAX_BYTES                  (256U) /*!< @brief Max number of bytes for the ABRDSI byte array #SYSTEMOBJECT_ABRDSI_PROPID_BA_URI */
#define SYSTEMOBJECT_ABRDSI_BA_ASSET_ID_MAX_BYTES         (128U) /*!< @brief Max number of bytes for the ABRDSI Asset ID byte array #SYSTEMOBJECT_ABRDSI_PROPID_BA_ASSET_ID */

#define SYSTEMOBJECT_ABRDSI_PROPID_BA_URI                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ABRDSI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)  /*!< @brief ABRDSInfo URI */
#define SYSTEMOBJECT_ABRDSI_PROPID_BA_ASSET_ID           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ABRDSI, SYSTEMOBJECT_PROP_TYPE_BA, 1U)  /*!< @brief ABRDSInfo Asset ID */
#define SYSTEMOBJECT_ABRDSI_NUM_BYTE_ARRAYS              (2U)

#define SYSTEMOBJECT_RTI_PROPID_I_EVENT_BASED            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_RTI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief RTI Scheduled Event Based Recording Flag */
#define SYSTEMOBJECT_RTI_PROPID_I_TIME_BASED             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_RTI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief RTI Scheduled Event Based Recording Flag */
#define SYSTEMOBJECT_RTI_PROPID_I_REVIEW_BUFFER          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_RTI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief RTI Review Buffer Recording Flag */
#define SYSTEMOBJECT_RTI_NUM_INTEGERS                    (3U)

#define SYSTEMOBJECT_IPTVDSI_PROPID_I_PORT_NUMBER                  SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_IPTVDSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief IPTVDSI UDP Port Number */
#define SYSTEMOBJECT_IPTVDSI_PROPID_I_BITRATE                      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_IPTVDSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief IPTVDSI expected bitrate in Kbps */
#define SYSTEMOBJECT_IPTVDSI_NUM_INTEGERS                          (2U)

#define SYSTEMOBJECT_IPTVDSI_PROPID_S_SOURCE_IP_ADDRESS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_IPTVDSI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief Source IP Address */
#define SYSTEMOBJECT_IPTVDSI_PROPID_S_DESTINATION_IP_ADDRESS       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_IPTVDSI, SYSTEMOBJECT_PROP_TYPE_STRING, 1U)   /*!< @brief Destination IP Multicast Address */
#define SYSTEMOBJECT_IPTVDSI_NUM_STRINGS                           (2U)

#define SYSTEMOBJECT_CADI_BA_MAX_BYTES                        (256U)     /*!< @brief Max number of bytes for the CADI byte array #SYSTEMOBJECT_CADI_PROPID_BA_CA_DESCRIPTORS */

#define SYSTEMOBJECT_CADI_PROPID_BA_CA_DESCRIPTORS            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CADI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief CA descriptor data */
#define SYSTEMOBJECT_CADI_NUM_BYTE_ARRAYS                     (1U)

#define SYSTEMOBJECT_CADI_PROPID_I_CA_DESCRIPTORS_LENGTH         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CADI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief CADI descriptor length*/
#define SYSTEMOBJECT_CADI_NUM_INTEGERS                     (1U)

#define SYSTEMOBJECT_DRMVI_BA_MAX_BYTES                   (512U)                                                                           /*!< @brief Max number of bytes for the DRMVI byte array */

#define SYSTEMOBJECT_DRMVI_PROPID_BA_DATA                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DRMVI, SYSTEMOBJECT_PROP_TYPE_BA, 0U)   /*!< @brief DRMVI Data bytes - Max number of bytes is #SYSTEMOBJECT_DRMVI_BA_MAX_BYTES */
#define SYSTEMOBJECT_DRMVI_NUM_BYTE_ARRAYS                (1U)

#define SYSTEMOBJECT_EABR_PROPID_I_CONTENT_PROTECTION_TYPE       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_EABR, SYSTEMOBJECT_PROP_TYPE_I, 0U)      /*!< @brief EABR Content Protection type */
#define SYSTEMOBJECT_EABR_NUM_INTEGERS                           (1U)

#define SYSTEMOBJECT_EABR_PROPID_BLOB_SECURITY_TOKEN             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_EABR, SYSTEMOBJECT_PROP_TYPE_BLOB, 0U)   /*!< @brief EABR Security Token */
#define SYSTEMOBJECT_EABR_NUM_BLOBS                              (1U)

#define SYSTEMOBJECT_EABR_PROPID_BA_ASSET_ID            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_EABR, SYSTEMOBJECT_PROP_TYPE_BA, 0U)  /*!< @brief EABR Asset ID */
#define SYSTEMOBJECT_EABR_PROPID_BA_HFECM               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_EABR, SYSTEMOBJECT_PROP_TYPE_BA, 1U)  /*!< @brief EABR HFECM */
#define SYSTEMOBJECT_EABR_NUM_BYTE_ARRAYS               (2U)

#define SYSTEMOBJECT_EABR_BA_MAX_BYTES                  (1024U) /*!< @brief Max number of bytes for the EABR byte array #SYSTEMOBJECT_EABR_PROPID_BA_ASSET_ID */
#define SYSTEMOBJECT_EABR_BA_HFECM_MAX_BYTES            (293U) /*!< @brief Max number of bytes for the EABR HFEMC byte array #SYSTEMOBJECT_EABR_PROPID_BA_HFECM */

#define SYSTEMOBJECT_CLCI_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCI, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)             /*!< @brief Language of the Service LANG ISO639*/
#define SYSTEMOBJECT_CLCI_NUM_LANGUAGES                  (1U)

#define SYSTEMOBJECT_CLCI_PROPID_I_CAPTION_SERVICE_NUMBER          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief Caption Service Number */
#define SYSTEMOBJECT_CLCI_PROPID_I_VIDEO_COMPONENT_ID              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief Video Component ID */
#define SYSTEMOBJECT_CLCI_PROPID_I_WIDE_ASPECT_RATIO               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief Display Aspect Ratio */
#define SYSTEMOBJECT_CLCI_PROPID_I_CAPTION_TYPE                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief Caption Type */
#define SYSTEMOBJECT_CLCI_NUM_INTEGERS                             (4U)

#define SYSTEMOBJECT_CLCSI_PROPID_I_STATUS               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CLCSI status property */
#define SYSTEMOBJECT_CLCSI_PROPID_I_SUBTITLE_HANDLE      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief CLCSI Subtitle handle */
#define SYSTEMOBJECT_CLCSI_PROPID_I_COMPONENT_ID         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CLCSI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief CLCSI Component ID */
#define SYSTEMOBJECT_CLCSI_NUM_INTEGERS                  (3U)

#define SYSTEMOBJECT_BRI_PROPID_I_BITRATE                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_BRI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief BRI Bitrate in kbps*/
#define SYSTEMOBJECT_BRI_PROPID_I_RESOLUTION             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_BRI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief BRI Vertical Resolution */
#define SYSTEMOBJECT_BRI_NUM_INTEGERS                    (2U)

#define SYSTEMOBJECT_SSUL_PROPID_I_DATA_BROADCAST_ID     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSUL, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief SSUL Data broadcast ID */
#define SYSTEMOBJECT_SSUL_PROPID_I_ASSOCIATION_TAG       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSUL, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief SSUL Association tag */
#define SYSTEMOBJECT_SSUL_NUM_INTEGERS                   (2U)


#define SYSTEMOBJECT_SSUM_PROPID_S_MESSAGE               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSUM, SYSTEMOBJECT_PROP_TYPE_STRING, 0U) /*!< @brief SSU message string */
#define SYSTEMOBJECT_SSUM_NUM_STRINGS                    (1U)

#define SYSTEMOBJECT_SSUM_PROPID_LANG_ISO639             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SSUM, SYSTEMOBJECT_PROP_TYPE_LANG, 0U)  /*!< @brief SSU message LANG ISO639*/
#define SYSTEMOBJECT_SSUM_NUM_LANGUAGES                  (1U)


#define SYSTEMOBJECT_UNTT_PROPID_I_TARGETING_TYPE        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTT, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief UNTT Targeting type */
#define SYSTEMOBJECT_UNTT_PROPID_I_CA_SYSTEM_ID          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTT, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief UNTT CA system ID */
#define SYSTEMOBJECT_UNTT_PROPID_I_CA_SUBSYSTEM_ID       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTT, SYSTEMOBJECT_PROP_TYPE_I, 2U)  /*!< @brief UNTT CA subsystem ID */
#define SYSTEMOBJECT_UNTT_PROPID_I_PRIVATE_DATA_LENGTH   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTT, SYSTEMOBJECT_PROP_TYPE_I, 3U)  /*!< @brief UNTT Private data length */
#define SYSTEMOBJECT_UNTT_NUM_INTEGERS                   (4U)

#define SYSTEMOBJECT_UNTT_PROPID_BLOB_PRIVATE_DATA       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTT, SYSTEMOBJECT_PROP_TYPE_BLOB, 0U)  /*!< @brief UNTT Private data */
#define SYSTEMOBJECT_UNTT_NUM_BLOBS                      (1U)

#define SYSTEMOBJECT_TXI_PROPID_I_TRANSCODING_PROFILE_ID             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_TXI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief TXI Transcoding Profile Id */
#define SYSTEMOBJECT_TXI_NUM_INTEGERS                                (1U)

#define SYSTEMOBJECT_CONTI_PROPID_S_CONTENT_FORMAT            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CONTI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief This property shall contain the <contentFormat> fragment of the res@protocolInfo string of the content */
#define SYSTEMOBJECT_CONTI_PROPID_S_ADDITIONAL_INFO           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CONTI, SYSTEMOBJECT_PROP_TYPE_STRING, 1U)   /*!< @brief This property shall contain the <additionalInfo> fragment of the res@protocolInfo string of the content */
#define SYSTEMOBJECT_CONTI_NUM_STRINGS                        (2U)

#define SYSTEMOBJECT_CDS_PROPID_I_MANUFACTURE_ID                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief CDS Manufacture Id */
#define SYSTEMOBJECT_CDS_PROPID_I_MODEL_ID                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief CDS Model Id */
#define SYSTEMOBJECT_CDS_PROPID_I_HARWADARE_ID                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief CDS Hardware Id */
#define SYSTEMOBJECT_CDS_PROPID_I_EXTENSIBLE_CODE_ID_VALUE       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief CDS Extensible Code id Bits */
#define SYSTEMOBJECT_CDS_PROPID_I_LAST_CDT_SUBTABLE_ID_VALUE     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief CDS Last CDT Subtable Id Bits  */
#define SYSTEMOBJECT_CDS_PROPID_I_EXTENSIBLE_CODE_ID_BITS        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 5U)    /*!< @brief CDS Extensible Code id Bits */
#define SYSTEMOBJECT_CDS_PROPID_I_LAST_CDT_SUBTABLE_ID_BITS      SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 6U)    /*!< @brief CDS Last CDT Subtable Id Bits  */
#define SYSTEMOBJECT_CDS_PROPID_I_CDS_TIMEOUT                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 7U)    /*!< @brief CDS Timeout */
#define SYSTEMOBJECT_CDS_PROPID_I_DOWNLOAD_TIMEOUT               SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 8U)    /*!< @brief CDS Download Timeout */
#define SYSTEMOBJECT_CDS_PROPID_I_SOFTWARE_VERSION_ID            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 9U)    /*!< @brief CDS Software Version id */
#define SYSTEMOBJECT_CDS_PROPID_I_COMPRESSION                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_CDS, SYSTEMOBJECT_PROP_TYPE_I, 10U)   /*!< @brief CDS Compression */
#define SYSTEMOBJECT_CDS_NUM_INTEGERS                            (11U)

#define SYSTEMOBJECT_DPLTI_PROPID_I_TRANSITION_TIME              SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLTI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DPLTI Transition time */
#define SYSTEMOBJECT_DPLTI_NUM_INTEGERS                          (1U)

#define SYSTEMOBJECT_DPLAI_PROPID_I_ASSET_INFO                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 0U)    /*!< @brief DPL Asset Info for indicating whether this is the 'to' or 'from' asset */
#define SYSTEMOBJECT_DPLAI_PROPID_I_ADM_ID                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 1U)    /*!< @brief DPL Asset Info ADM Id */
#define SYSTEMOBJECT_DPLAI_PROPID_I_PL_ID                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 2U)    /*!< @brief DPL Asset Info Playlist Id */
#define SYSTEMOBJECT_DPLAI_PROPID_I_PL_INDEX                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 3U)    /*!< @brief DPL Asset Info Playlist Index */
#define SYSTEMOBJECT_DPLAI_PROPID_I_PL_DOWNLOAD_TIMEDATE         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 4U)    /*!< @brief DPL Asset Info Playlist Download Time/Date */
#define SYSTEMOBJECT_DPLAI_PROPID_I_EVENT_TYPE                   SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 5U)    /*!< @brief DPL Asset Info Event Type */
#define SYSTEMOBJECT_DPLAI_PROPID_I_PART_DURATION                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 6U)    /*!< @brief DPL Asset Info Part Duration */
#define SYSTEMOBJECT_DPLAI_PROPID_I_TRICK_MODE_CONTROL           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 7U)    /*!< @brief DPL Asset Info Trick Mode Control */
#define SYSTEMOBJECT_DPLAI_PROPID_I_ASSET_START_OFFSET           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 8U)    /*!< @brief DPL Asset Info Asset Start Offset */
#define SYSTEMOBJECT_DPLAI_PROPID_I_ASSET_END_OFFSET             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 9U)    /*!< @brief DPL Asset Info Asset End Offset */
#define SYSTEMOBJECT_DPLAI_PROPID_I_LOCAL_CONTENT                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 10U)   /*!< @brief DPL Asset Info Local Content */
#define SYSTEMOBJECT_DPLAI_PROPID_I_PL_DOWNLOAD_TIME_MS          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 11U)   /*!< @brief DPL Asset Info Playlist Download Time in milliseconds */
#define SYSTEMOBJECT_DPLAI_PROPID_I_REPORTING_THRESHOLD          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_I, 12U)   /*!< @brief DPL Asset Info Reporting Threshold*/
#define SYSTEMOBJECT_DPLAI_NUM_INTEGERS                          (13U)

#define SYSTEMOBJECT_DPLAI_PROPID_S_PRIMARY_PROVIDER_ID          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)   /*!< @brief DPL Asset Info Primary Provider Id */
#define SYSTEMOBJECT_DPLAI_PROPID_S_SECONDARY_PROVIDER_ID        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_STRING, 1U)   /*!< @brief DPL Asset Info Secondary Provider Id */
#define SYSTEMOBJECT_DPLAI_PROPID_S_PRIMARY_ASSET_ID             SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_STRING, 2U)   /*!< @brief DPL Asset Info Primary Asset Id */
#define SYSTEMOBJECT_DPLAI_PROPID_S_SECONDARY_ASSET_ID           SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_STRING, 3U)   /*!< @brief DPL Asset Info Secondary Asset Id */
#define SYSTEMOBJECT_DPLAI_PROPID_S_REPORTING_SERVER_URL         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLAI, SYSTEMOBJECT_PROP_TYPE_STRING, 4U)   /*!< @brief DPL Asset Info Reporting Server URL */
#define SYSTEMOBJECT_DPLAI_NUM_STRINGS                           (5U)

#define SYSTEMOBJECT_SDUI_PROPID_I_RUNNING_STATUS                SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDUI, SYSTEMOBJECT_PROP_TYPE_I, 0U)       /*!< @brief SDUI running status */
#define SYSTEMOBJECT_SDUI_PROPID_I_SERVICE_ID                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_SDUI, SYSTEMOBJECT_PROP_TYPE_I, 1U)       /*!< @brief SDUI service id */
#define SYSTEMOBJECT_SDUI_NUM_INTEGERS                           (2U)


#define SYSTEMOBJECT_MSRI_PROPID_I_TYPE                          SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSRI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief MS Report Info Type */
#define SYSTEMOBJECT_MSRI_NUM_INTEGERS                           (1U)

#define SYSTEMOBJECT_MSAD_PROPID_S_DIAGNOSTICS_JSON_FRAGMENT     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_MSAD, SYSTEMOBJECT_PROP_TYPE_STRING, 0U)  /*!< @brief MSAD AbrDiagnosticsJSONFragment */
#define SYSTEMOBJECT_MSAD_NUM_STRINGS                            (1U)
#define SYSTEMOBJECT_UNTOUI_PROPID_I_ACTION_TYPE                 SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTOUI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief UNTOUI Action type */
#define SYSTEMOBJECT_UNTOUI_PROPID_I_OUI                         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTOUI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief UNTOUI Organizationally Unique Identifier */
#define SYSTEMOBJECT_UNTOUI_PROPID_I_PROCESSING_ORDER            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTOUI, SYSTEMOBJECT_PROP_TYPE_I, 2U)  /*!< @brief UNTOUI Processing order */
#define SYSTEMOBJECT_UNTOUI_NUM_INTEGERS                         (3U)

#define SYSTEMOBJECT_UNTHWC_PROPID_I_MODEL                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTHWC, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief UNTHWC Model */
#define SYSTEMOBJECT_UNTHWC_PROPID_I_VERSION                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTHWC, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief UNTHWC Hardware Version */
#define SYSTEMOBJECT_UNTHWC_NUM_INTEGERS                         (2U)

#define SYSTEMOBJECT_UNTSWC_PROPID_I_MODEL                       SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTSWC, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief UNTSWC Model */
#define SYSTEMOBJECT_UNTSWC_PROPID_I_VERSION                     SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_UNTSWC, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief UNTSWC Software Version */
#define SYSTEMOBJECT_UNTSWC_NUM_INTEGERS                         (2U)

#define SYSTEMOBJECT_ABRI_PROPID_I_CURRENT_ASSET_TYPE            SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ABRI, SYSTEMOBJECT_PROP_TYPE_I, 0U)   /*!< @brief ABR Info Current asset type */
#define SYSTEMOBJECT_ABRI_PROPID_I_ASSET_SIZE                    SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_ABRI, SYSTEMOBJECT_PROP_TYPE_I, 1U)   /*!< @brief ABR Info Asset size in milliseconds */
#define SYSTEMOBJECT_ABRI_NUM_INTEGERS                           (2U)

#define SYSTEMOBJECT_DPLSI_PROPID_I_SPEED                        SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLSI, SYSTEMOBJECT_PROP_TYPE_I, 0U)  /*!< @brief DPLSI Playback Speed */
#define SYSTEMOBJECT_DPLSI_PROPID_I_TIME                         SYSTEMOBJECT_MAKEPROP(SYSTEMOBJECT_TYPE_DPLSI, SYSTEMOBJECT_PROP_TYPE_I, 1U)  /*!< @brief DPLSI time at which the playback speed change took effect, expressed in ms since midnight */
#define SYSTEMOBJECT_DPLSI_NUM_INTEGERS                          (2U)



/*!< @brief ElementaryStreamInfo Component Id */
/******************************************************************************/


/** @cond PUBLIC_API */
/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object.
  *
  *  @param[in]  sys_object_type The type number of the registered class.
  *  @param[in]  num_integers The number of properties of type uint32_t.
  *  @param[in]  num_strings The number of properties of type SYSTEMSTRING.
  *  @param[in]  num_languages The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays The number of Byte Arrays.
  *  @param[in]  num_ba_elements The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays The number of Integer Arrays.
  *  @param[in]  num_ia_elements The number of elements in each Integer Array.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  *
  */
/*===========================================================================*/
SYSTEM_STATUS
SYSTEMOBJECT_RegisterType(SYSTEMOBJECT_TYPE sys_object_type,
                          uint32_t num_integers,
                          uint32_t num_strings,
                          uint32_t num_languages,
                          uint32_t num_locators,
                          uint32_t num_byte_arrays,
                          const uint32_t *num_ba_elements,
                          uint32_t num_integer_arrays,
                          const uint32_t *num_ia_elements);

/*===========================================================================*/
/**  @brief Allows clients within the system to create a system object.
  *
  *  @param[in]  sys_object_type The type of system object to be created.
  *  @param[out] sys_object_handle Returned handle to the created sys object.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been
  *        created and a handle for reference returned.
  *
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE sys_object_type,
                                  SYSTEMOBJECT_HANDLE *sys_object_handle);

/*===========================================================================*/
/**  @brief Allows clients within the system to delete a system object. The
  *         function acts recursively on all contained objects such as child
  *         SYSTEMOBJECTs, SYSTEMLOCATORs and SYSTEMSTRINGs. They will each
  *         have their delete function called but of course their true
  *         deletion will be subject to the reference counting rules.
  *
  *  @param[in] sys_object_handle Handle to the sys object to be deleted.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, the reference count on the specified system object
  *        has been decremented and if ref count == 0 the sys object deleted
  *        from the system.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Delete(SYSTEMOBJECT_HANDLE sys_object_handle);


/*===========================================================================*/
/**  @brief Allows clients within the system to clone a system object.
  *
  *  @param[in]  sys_object_handle The system object handle to be cloned.
  *  @param[out] new_sys_object_handle The cloned system object handle.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Delete().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Clone(SYSTEMOBJECT_HANDLE sys_object_handle,
                                 SYSTEMOBJECT_HANDLE *new_sys_object_handle);


/*===========================================================================*/
/**  @brief Allows clients within the system to add a system object to be
  *         to another system object. The object then becomes a child of the
  *         parent. The child object must have been either created or cloned
  *         before being added. The ownership of the handle of the child
  *         passed to this function will then belong to the parent object and
  *         will be deleted at the same time as the parent.
  *
  *  @param[in] parent_sys_object_handle The handle to the parent object.
  *  @param[in] child_sys_object_handle The handle of the child object.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been added
  *        to the given parent object.
  *
  *  @sa SYSTEMOBJECT_Create().
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_AddChild(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                    SYSTEMOBJECT_HANDLE child_sys_object_handle);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the number of child
  *         system objects contained within a specified system object. This
  *         method retrieves the number of system objects one level down within
  *         the specified system object (i.e. not the children's children).
  *
  *  @param[in]  parent_sys_object_handle Handle to the system object.
  *  @param[out] num_child_objects Returned number of children system objects.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetChildObjectHandle().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetNumChildObjects(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                              uint32_t *num_child_objects);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a system object
  *         handle for the specified child system object. The returned child
  *         handle is NOT a clone so it does not need to be (and should not be)
  *         deleted.
  *
  *  @param[in]  parent_sys_object_handle Handle to the parent system object.
  *  @param[in]  child_object_num ID of the child system object obtained from
  *              the call to #SYSTEMOBJECT_GetNumChildObjects.
  *  @param[out] child_sys_object_handle The system object handle to the
  *              specified child system object handle.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetNumChildObjects().
  *  @sa SYSTEMOBJECT_GetType().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetChildObjectHandle(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                                uint32_t child_object_num,
                                                SYSTEMOBJECT_HANDLE *child_sys_object_handle);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the sys object type
  *         from the specified system object handle.
  *
  *  @param[in]  sys_object_handle Handle to the system object.
  *  @param[out] sys_object_type The type of system object returned for the
  *              specified system object handle.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetType(SYSTEMOBJECT_HANDLE sys_object_handle,
                                   SYSTEMOBJECT_TYPE *sys_object_type);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve the size in bytes of
  *         buffer space required for a serialise operation. This will include
  *         space required by an object's child objects.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[out] sys_object_size The size, in bytes, of the de-serialised
  *              specified system object.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_Deserialise().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetSize(SYSTEMOBJECT_HANDLE sys_object_handle, uint32_t *sys_object_size);


/*===========================================================================*/
/**  @brief Allows clients within the system to serialise the specified system
  *         object into the supplied buffer.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     sys_object_buffer The buffer to which the system object is
  *                 to be serialised.
  *  @param[in,out] size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes written to the buffer at the end of the serialise
  *                 process.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Deserialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Serialise(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     uint8_t *sys_object_buffer,
                                     uint32_t *size);


/*===========================================================================*/
/**  @brief Allows clients within the system to deserialise the specified
  *         buffer into a sys object.
  *
  *  @param[in]     sys_object_buffer The buffer that contains the serialised
  *                 system object.
  *  @param[out]    sys_object_handle Returned handle to the sys object.
  *  @param[in,out] size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes read from the buffer at the end of the deserialise
  *                 process.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Deserialise(uint8_t* sys_object_buffer,
                                       SYSTEMOBJECT_HANDLE *sys_object_handle,
                                       uint32_t *size);


/*===========================================================================*/
/**  @brief Allows clients within the system to set an integer property on
  *         the specified system object.
  *
  *         Note that only the creator of an object may write to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be set.
  *  @param[in] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetInteger().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      uint32_t prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve an integer property
  *         on the specified system object. Only properties that have been set
  *         may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetInteger().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetInteger(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      uint32_t *prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to set a string property on the
  *         specified system object. The ownership of the SYSTEMSTRING_Handle
  *         passed to this function will then belong to the object and will be
  *         deleted at the same time as the object. It should therefore be a
  *         clone unless it has been created purely to belong to the object.
  *
  *         Note that only the creator of an object may write to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_GetString().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetString(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     SYSTEMOBJECT_PROPID property_id,
                                     SYSTEMSTRING_Handle prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a string property on
  *         the specified system object. The returned handle is NOT a clone so
  *         it does not need to be (and should not be) deleted. Only properties
  *         that have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetString().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetString(SYSTEMOBJECT_HANDLE sys_object_handle,
                                     SYSTEMOBJECT_PROPID property_id,
                                     SYSTEMSTRING_Handle *prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to set a byte array property on
  *         the specified system object.
  *
  *         Note that only the creator of an object may write to the object.

  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] byte_array Pointer to byte array to set. {SIZEPARAM(num_bytes) SIZECONST(UNDEFINED)}
  *  @param[in] num_bytes Size of input array. Must not exceed the maximum size
  *             specified by the object type,
  *             e.g. SYSTEMOBJECT_CACI_BA_MAX_BYTES.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetByteArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetByteArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        const uint8_t *byte_array,
                                        uint32_t num_bytes);


/*===========================================================================*/
/**  @brief Allows clients within the system to get a byte array property on
  *         the specified system object. Only properties that have been set may
  *         be retrieved.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[out]    byte_array Pointer to byte array buffer to retrieve data.
  *  @param[in,out] array_size On input, size of array buffer. On output, size
  *                 of array retrieved.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetByteArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetByteArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        uint8_t *byte_array,
                                        uint32_t *array_size);


/*===========================================================================*/
/**  @brief Allows clients within the system to set a system locator property
  *         on the specified system object. The ownership of the
  *         SYSTEMLOCATOR_Handle passed to this function will then belong to
  *         the object and will be deleted at the same time as the object.
  *         It should therefore be a clone unless it has been created purely to
  *         belong to the object.
  *
  *         Note that only the creator of an object may write to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetLocator().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetLocator(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      SYSTEMLOCATOR_Handle prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve a system locator
  *         property on the specified system object.  The returned handle is
  *         NOT a clone so it does not need to be (and should not be) deleted.
  *         Only properties that have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetLocator().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetLocator(SYSTEMOBJECT_HANDLE sys_object_handle,
                                      SYSTEMOBJECT_PROPID property_id,
                                      SYSTEMLOCATOR_Handle *prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to set an ISO639 language property
  *         on the specified system object.
  *
  *         Note that only the creator of an object may write to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetLanguage().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetLanguage(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_PROPID property_id,
                                       SYSTEMLANG_ISO639 prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to retrieve an ISO639 language
  *         property on the specified system object. Only properties that
  *         have been set may be retrieved.
  *
  *  @param[in]  sys_object_handle Handle to the sys object.
  *  @param[in]  property_id ID of the property to be retrieved.
  *  @param[out] prop_value Value of the property.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetLanguage().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetLanguage(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_PROPID property_id,
                                       SYSTEMLANG_ISO639 *prop_value);


/*===========================================================================*/
/**  @brief Allows clients within the system to set an integer array property
  *         on the specified system object.
  *
  *         Note that only the creator of an object may write to the object.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be retrieved.
  *  @param[in] int_array Pointer to byte array to set.
  *  @param[in] num_elements Number of elements in input array. Must not exceed
  *             the maximum size specified by the object type,
  *             e.g. SYSTEMOBJECT_CASI_IA_MAX_ELEMENTS.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetIntegerArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetIntegerArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           SYSTEMOBJECT_PROPID property_id,
                                           const uint32_t *int_array,
                                           uint32_t num_elements);


/*===========================================================================*/
/**  @brief Allows clients within the system to get an integer array property
  *         on the specified system object. Only properties that have been set
  *         may be retrieved.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[out]    int_array Pointer to int array buffer to retrieve data into.
  *  @param[in,out] num_elements On input, number of elements in array buffer.
  *                 On output, number of elements in retrieved array.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetIntegerArray().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetIntegerArray(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           SYSTEMOBJECT_PROPID property_id,
                                           uint32_t *int_array,
                                           uint32_t *num_elements);



/*===========================================================================*/
/**  @brief Allows clients within the system to compare one system object
  *         with another.
  *
  *  @param[in] sys_object_handle1 - The first system object handle
  *  @param[in] sys_object_handle2 -  The second system object handle
  *  @param[out] match -  The resultant boolean. true if a match
  *
  *  @return Returns #SYSTEM_STATUS_OK if request is successful,
  *          #SYSTEM_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Create
  *  @sa SYSTEMOBJECT_Delete
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_Compare(  SYSTEMOBJECT_HANDLE sys_object_handle1,
                                     SYSTEMOBJECT_HANDLE sys_object_handle2,
                                     bool *match);


/*===========================================================================*/
/**  @brief Allows clients within the system to delete a specified child system object
  *         from the tree of a parent system object.
  *         The deleted child handle can not be accessed once it is deleted.
  *         This method will cascade the delete, removing any children of the child object
  *
  *  @param[in]  parent_sys_object_handle Handle to the parent system object.
  *  @param[in]  child_sys_object_handle The system object handle to the
  *              specified child system object handle.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetNumChildObjects().
  *  @sa SYSTEMOBJECT_AddChild().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeleteChild(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                       SYSTEMOBJECT_HANDLE child_sys_object_handle);


/*===========================================================================*/
/**  @brief Allows clients within the system to register a type of system
  *         object.
  *
  *  This variant allows the SYSTEMOBJECT to be created in the memory pool
  *  defined by @a mempool and the integer, string and array elements to be
  *  defined in the more efficient manner.
  *
  *  @param[in]  sys_object_type              The type number of the registered class.
  *  @param[in]  mempool                      The memory pool in which this system object should be created in.{HANDLE}
  *  @param[in]  num_integers                 The number of properties of type uint32_t.
  *  @param[in]  p_integer_definitions        The definition of the integers types.
  *  @param[in]  num_strings                  The number of properties of type SYSTEMSTRING.
  *  @param[in]  p_string_definitions         The definition of the string types.
  *  @param[in]  num_languages                The number of properties of type SYSTEMLANG.
  *  @param[in]  num_locators                 The number of properties of type SYSTEMLOCATOR.
  *  @param[in]  num_byte_arrays              The number of Byte Arrays.
  *  @param[in]  num_ba_elements             The number of elements in each Byte Array.
  *  @param[in]  num_integer_arrays           The number of Integer Arrays.
  *  @param[in]  p_integer_arrays_definitions The definition of the integer array types.
  *  @param[in]  num_ia_elements             The number of elements in each Integer Array.
  *  @param[in]  num_blobs                    The number of BLOBs.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a new system object type has been registered and
  *        may now be used in all other SYSTEMOBJECT calls.
  *
  *  @sa SYSTEMOBJECT_Create().
  *
  *  Example usage:
  *          status = SYSTEMOBJECT_RegisterType(SIM_SYSTEMOBJECT_TYPE_CARR_NWK,
  *  g_sim_plugin_memory_pool_handle,
  *  5,
  *   "iissb"
  *  // p_integer_definitions -
  *  integer - integer - short - short - byte
  *  …
  *  2,      // num_integer_arrays,
  *  "sb"    // p_integer_arrays_definitions - 1 array of shorts and 1 array of bytes
                                           );
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_RegisterTypeEx(SYSTEMOBJECT_TYPE sys_object_type,
                                       MEMMAN_API_MemoryPoolHandle *mempool,
                                       uint32_t                    num_integers,
                                       const char                  *p_integer_definitions,
                                       uint32_t                    num_strings,
                                       uint32_t                    num_languages,
                                       uint32_t                    num_locators,
                                       uint32_t                    num_byte_arrays,
                                       const uint32_t              *num_ba_elements,
                                       uint32_t                    num_integer_arrays,
                                       const char                  *p_integer_arrays_definitions,
                                       const uint32_t              *num_ia_elements,
                                       uint32_t                    num_blobs);


/*===========================================================================*/
/**  @brief Allows clients within the system to create a system object.
  *
  *  This variant allows a main SYSTEMOBJECT to be created in the memory pool
  *  defined by @a mempool.
  *
  *  @param[in]  sys_object_type    The type of system object to be created.
  *  @param[in]  mempool            The memory pool in which this system object should be created in.{HANDLE}
  *  @param[out] sys_object_handle Returned handle to the created sys object.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @post If successful, a system object of the specified type has been
  *        created and a handle for reference returned.
  *
  *  @sa SYSTEMOBJECT_Delete().
  *  @sa SYSTEMOBJECT_Clone().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_CreateEx(SYSTEMOBJECT_TYPE sys_object_type,
                                    MEMMAN_API_MemoryPoolHandle  *mempool,
                                    SYSTEMOBJECT_HANDLE         *sys_object_handle);

/*===========================================================================*/
/**  @brief Allows clients within the system to set a blob property on
  *         the specified system object.
  *
  *         Note1 Only the creator of an object may write to the object.
  *         Note2 Only SystemObject that have been created using the RegisterEx or CreateEx methods support blob properties.
  *         Note3 Upon setting, SystemObject will try and allocate sufficient memory from the registered client's memory pool.
  *
  *  @param[in] sys_object_handle Handle to the sys object.
  *  @param[in] property_id ID of the property to be set.
  *  @param[in] blob Pointer to blob to set. {SIZEPARAM(blob_length) SIZECONST(UNDEFINED)}
  *  @param[in] blob_length Size of blob.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_GetByteArray().
  *  @sa SYSTEMOBJECT_RegisterEx().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_SetBlob(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        const uint8_t *blob,
                                        uint32_t blob_length);

/*===========================================================================*/
/**  @brief Allows clients within the system to get a blob property on
  *         the specified system object. Only properties that have been set may
  *         be retrieved.
  *
  *         Note1 provided blob buffer shall be big enough to hold the entire blob, otherwise an error will be returned and blob_length parameter will be set to the actual size.
  *
  *  @param[in]     sys_object_handle Handle to the sys object.
  *  @param[in]     property_id ID of the property to be retrieved.
  *  @param[in]     blob Pointer to buffer to retrieve blob data.
  *  @param[in,out] blob_length On input, size of buffer. On output, actual size
  *                 of array retrieved.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET if property is not set.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any other error.
  *
  *  @sa SYSTEMOBJECT_SetBlob().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_GetBlob(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        SYSTEMOBJECT_PROPID property_id,
                                        uint8_t *blob,
                                        uint32_t *blob_length);


/*===========================================================================*/
/**  @brief Allows clients within the system to deserialise the specified
  *         buffer into a sys object.
  *
  *  @param[in]     sys_object_buffer The buffer that contains the serialised
  *                 system object.
  *  @param[in]     mempool The memory pool in which the system object is created.{HANDLE}
  *  @param[out]    sys_object_handle Returned handle to the sys object.
  *  @param[in,out] size On input, this is the size of the buffer and should
  *                 be at least as large as the value returned by
  *                 #SYSTEMOBJECT_GetSize. On output, it indicates the number
  *                 of bytes read from the buffer at the end of the deserialise
  *                 process.
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @sa SYSTEMOBJECT_Serialise().
  *  @sa SYSTEMOBJECT_GetSize().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeserialiseEx(uint8_t* sys_object_buffer,
                                       MEMMAN_API_MemoryPoolHandle  *mempool,
                                       SYSTEMOBJECT_HANDLE *sys_object_handle,
                                       uint32_t *size);


/*===========================================================================*/
/**  @brief Allows clients within the system to de-register all types associated with a specific
  *         memory pool.
  *
  *  This function de-registers all system object types registered using SYSTEMOBJECT_RegisterTypeEx()
  *  for a specific memory pool.
  *
  *  @param[in] mempool The memory pool in which the system object types to be de-registered are stored.{HANDLE}
  *
  *  @retval #SYSTEMOBJECT_STATUS_OK if request is successful.
  *  @retval #SYSTEMOBJECT_STATUS_NOT_OK on any error.
  *
  *  @pre All objects created from types registered with this memory pool must have been deleted before this method is called.
  *
  *  @sa SYSTEMOBJECT_RegisterTypeEx().
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMOBJECT_DeregisterAllTypesEx(MEMMAN_API_MemoryPoolHandle *mempool);




/** @endcond */


/* @} */

#ifdef SYSTEMOBJECT_DEBUG

SYSTEM_STATUS SYSTEMOBJECT_Create_DEBUG(SYSTEMOBJECT_TYPE sys_object_type,
                                        SYSTEMOBJECT_HANDLE *sys_object_handle,
                                        const char *file,
                                        int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_CreateEx_DEBUG(SYSTEMOBJECT_TYPE sys_object_type,
                                          MEMMAN_API_MemoryPoolHandle  *mempool,
                                          SYSTEMOBJECT_HANDLE         *sys_object_handle,
                                          const char *file,
                                          int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_Delete_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                        const char *file,
                                        int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_Clone_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                       SYSTEMOBJECT_HANDLE *new_sys_object_handle,
                                       const char *file,
                                       int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_AddChild_DEBUG(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                          SYSTEMOBJECT_HANDLE child_sys_object_handle,
                                          const char *file,
                                          int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_DeleteChild_DEBUG(SYSTEMOBJECT_HANDLE parent_sys_object_handle,
                                             SYSTEMOBJECT_HANDLE child_sys_object_handle,
                                             const char *file,
                                             int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_Serialise_DEBUG(SYSTEMOBJECT_HANDLE sys_object_handle,
                                           uint8_t *sys_object_buffer,
                                           uint32_t *size,
                                           const char *file,
                                           int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_Deserialise_DEBUG(uint8_t* sys_object_buffer,
                                             SYSTEMOBJECT_HANDLE *sys_object_handle,
                                             uint32_t *size,
                                             const char *file,
                                             int32_t line);

SYSTEM_STATUS SYSTEMOBJECT_DumpObjects_DEBUG(const char *file,
                                             int32_t line);
#define SYSTEMOBJECT_DumpObjects()                                                  SYSTEMOBJECT_DumpObjects_DEBUG(__FILE__, __LINE__)
#define SYSTEMOBJECT_Create(sys_object_type, sys_object_handle)                     SYSTEMOBJECT_Create_DEBUG((sys_object_type), (sys_object_handle),__FILE__, __LINE__)
#define SYSTEMOBJECT_CreateEx(sys_object_type, mempool, sys_object_handle)          SYSTEMOBJECT_CreateEx_DEBUG((sys_object_type), (mempool), (sys_object_handle), __FILE__, __LINE__)
#define SYSTEMOBJECT_Delete(sys_object_handle)                                      SYSTEMOBJECT_Delete_DEBUG((sys_object_handle), __FILE__, __LINE__)
#define SYSTEMOBJECT_Clone(sys_object_handle, new_sys_object_handle)                SYSTEMOBJECT_Clone_DEBUG((sys_object_handle), (new_sys_object_handle), __FILE__, __LINE__)
#define SYSTEMOBJECT_AddChild(parent_sys_object_handle, child_sys_object_handle)    SYSTEMOBJECT_AddChild_DEBUG((parent_sys_object_handle), (child_sys_object_handle), __FILE__, __LINE__)
#define SYSTEMOBJECT_DeleteChild(parent_sys_object_handle, child_sys_object_handle) SYSTEMOBJECT_DeleteChild_DEBUG((parent_sys_object_handle), (child_sys_object_handle), __FILE__, __LINE__)
#define SYSTEMOBJECT_Serialise(sys_object_handle, sys_object_buffer, size)          SYSTEMOBJECT_Serialise_DEBUG((sys_object_handle), (sys_object_buffer), (size), __FILE__, __LINE__)
#define SYSTEMOBJECT_Deserialise(sys_object_buffer, sys_object_handle, size)        SYSTEMOBJECT_Deserialise_DEBUG((sys_object_buffer), (sys_object_handle), (size), __FILE__, __LINE__)

#else
#define SYSTEMOBJECT_DumpObjects() do { ; } while (0)
#endif

#ifdef __cplusplus
}
#endif

/** @endcond */

#endif  /* SYSTEMOBJECT_H_ */

