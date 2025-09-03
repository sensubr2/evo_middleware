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
*  File Name           :  hdishim_demux.h
*  Author               :
*  Originated          :  23/04/2012
*
*  Description         :  Implementation of Demux Sharing
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:
*  $Revision:   1.1  $$Author:   Karthik S                  $$Date:   April 23 2012 19:09:29
*******************************************************************************/

/*
    CQ=>ULive01468700 - Reporting total Section filters in a demux group to CORE through new API - vCI_262
    CQ=>ULive01486621-Initial changes to support for NSR support CI_403
    CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
    CQ=>ULive02219895 - Depracation of few API's to support changes for nSR CI_489
    CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface CI_506
    CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface CI_518
*/

#ifndef __HDISHIM_DEMUX_H__
#define __HDISHIM_DEMUX_H__
#include "hdifront.h"
#include "type.h"


/* CQ=>ULive01274174 - Extending the Section request API so that the section filters could be configured better (HDIRequestSectionAcquisitionXtEx) v2.80.1 */

/* maximum length of the section filter configuration that can be set */
#define DEMUX_SECT_FILTER_CONFIG_LENGTH          12

/* If this flag is set then the filter would stop filtering after one section has been matched */
#define DEMUX_SECT_FILTER_CW_ONE_SHOT            0x01

/* Flag is set for tables where CRC fields are available, so that driver performs the CRC validation */
#define DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED     0x02

/* Flag is set if CORE requires the CRC failure notification */
#define DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED  0x04

typedef struct
{
/*  each bits of control_word shall have a meaning as defined in DEMUX_SECT_FILTER_CW_*** */
	ULONG  control_word;

/* Array of bytes that the section shall match when qualified with the mask */
/* Select positive (mode bit = 0) or negative (mode bit =1) filtering. Each bits of this array relates to the bit in the same position in the value array.
Note:- In the CDI drivers, the mode bits are unused after first 8 values and positive filtering is selected by default  */
	UBYTE   value[DEMUX_SECT_FILTER_CONFIG_LENGTH];
	UBYTE   mode [DEMUX_SECT_FILTER_CONFIG_LENGTH];

/* The qualifying mask, which defines, which bits to filter on, has to match the section being filtered. Each bit of this array relates to the bit in the same position in the value array */
    UBYTE   mask [DEMUX_SECT_FILTER_CONFIG_LENGTH];

/* the pid corresponding to the section filter */
    USHORT   pid;
}SECTION_FILTER_PARAMS;



#define DMCX_HDRECORD          (0x000001)
#define DMCX_HDPLAYBACK        (0x000002)
#define DMCX_SECTFILTER        (0x000004)
#define DMCX_PIDFILTER         (0x000008)
#define DMCX_DESCRAMBLE        (0x000010)
#define DMCX_FRONTEND          (0x000020)
#define DMCX_DECODER           (0x000040)
#define DMCX_HARDWARE_CRC      (0x000080)
#define DMCX_MEMORY_FRONTEND   (0x000100)
#define DMCX_IP_FRONTEND       (0x000200)
#define MAX_FE_SUPPORTED            64
#define MAX_DECODERS_SUPPORTED      64

#define ESD_SUBTITLE_TTML            (0x27) /*TTML SUBTITLE*/

typedef struct demux_capability_ex
{
    ULONG capability;               /* Demux Capabilities */
    UBYTE num_data_filters;         /* num Data filters to core */
    UBYTE num_section_filters;      /* num section filters to core*/
#ifdef FEATURE_SWESP
    UBYTE shared_decoder_support;   /* shared decoder support to core for substitution */
#endif /* FEATURE_SWESP */
#if defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
    UBYTE reserved_for_live_via_swtsp;  /* demux is reserved for playback chain of live via swtsp */
#endif /* defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP) */
    DEVICE_NO   rf_frontends[MAX_FE_SUPPORTED];
    DEVICE_NO   memory_frontends[MAX_FE_SUPPORTED];
    DEVICE_NO   ip_frontends[MAX_FE_SUPPORTED];
       /* List of FE devices can be connected to the demux,
       INVALID_DEVICE_NUMBER should be added in the end of
       device list */
    DEVICE_NO   decoders[MAX_DECODERS_SUPPORTED];
       /* List of Decoder devices can be connected to the
       demux, INVALID_DEVICE_NUMBER should be added in the end
       of device list */

} DEMUX_CAPABILITY_EX;


/* Demux Info */
typedef struct demux_info
{
    DEVICE_NO     demux_no;      /* demux number */
    DEMUX_CAPABILITY_EX *capabilties_ex;
} DemuxInfo;

/* Demux Group structure */

typedef struct _demux_group_capabilities
{
    USHORT     num_section_filters;      /* Number of section filters supported in the demux group */
    USHORT     num_demuxes;              /* Number of demuxes supported in the demux group */
    DemuxInfo  *demux_info;           /* list of Caps/Info of demuxes supported for this Demux group */

}DEMUX_GROUP_CAPABILITIES;





typedef enum _frontend_type
{
    FRONTEND_INVALID,
    FRONTEND_SATELLITE  = 0x0001,
    FRONTEND_CABLE      = 0x0002,
    FRONTEND_TERRISTRIAL= 0x0004,
    FRONTEND_MEMORY     = 0x0008,
    FRONTEND_IP         = 0x0010
}FRONTEND_TYPE_EX;

typedef enum{
  SATELLITE_DVB_S,
  SATELLITE_DVB_S2,
  SATELLITE_ABS_S,
  CABLE_ANNEX_A,
  CABLE_ANNEX_B,
  CABLE_ANNEX_C,
  CABLE_ANNEX_D,
  CABLE_ANALOGUE,
  CABLE_DVB_C2,
  TERR_DVB_T,
  TERR_DVB_T2,
  TERR_ATSC,
  TERR_ISDB_T,
  TERR_ANALOGUE,
}TUNER_MODE;

typedef enum _hdishim_ca_pid_type
{
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_INVALID       = 0x00,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_EMM           = 0x01,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_AUDIO_ECM     = 0x02,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_VIDEO_ECM     = 0x03,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT_ECM  = 0x04,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_SUBTITLE_ECM  = 0x05,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT      = 0x06,
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_LAST          = 0x07
}HDISHIM_RECORD_TS_CHANNEL_PID_TYPE;

typedef struct fe_modulation
{
    ULONG  qam; /* QAM_MODE  */
    ULONG  psk;
    ULONG  analogue;
    ULONG  vsb;   /* ATSC_MODULATION */
}DTTV_FRONTEND_MODULATION;

typedef struct digital_fe_caps
{
    TUNER_MODE           mode; /* TERRESTRIAL based TUNER_MODE */
    DTTV_FRONTEND_MODULATION  mod;
    UBYTE                reserved[32];
} DIGITAL_FRONTEND_CAPSXT;

typedef struct cable_fe_caps
{
    TUNER_MODE   mode; /* cable based TUNER_MODE */
    void*       extension_info;
    ULONG       tuning_step;
    BOOLEAN     auto_scanning;
    BOOLEAN     analogue_fe;
    BOOLEAN     auto_symbol;
    USHORT      supported_qam_bitmap; /* QAM_TYPE */
    USHORT      channel_width;
    USHORT      capture_range;
    UBYTE       reserved[32];
} CABLE_FRONTEND_CAPS;

typedef struct _rf_frontend
{
   SHORT phy_dev_no; /* physical device number from tuner0, tuner1 onwards */
   int fe_type; /* refers one or more combination of FRONTEND_TYPE_EX;FRONTEND_INVALID is assigned till the tuner is identified */
   FRONTEND_TYPE_EX active_fe_type; /* used to find active device index from feIndexMask; INVALID(0xFF) is assigned till the tuner is active */
   SHORT satFeIndex; /* index of SAT FE; INVALID(0xFF) is assigned when SAT FE is not available */
   SHORT cableFeIndex; /* index of CABLE FE; INVALID(0xFF) is assigned when CABLE FE is not available */
   SHORT TerrFeIndex; /* index of TERR FE; INVALID(0xFF) is assigned when TERR FE is not available */
   BOOLEAN      isMultiModeTuner;  /* to identify multimode tuner which refers the same physical tuner */
   BOOLEAN      isPluggable; /* to identify whether it is USB tuner or RF tuner */
   BOOLEAN      isInserted; /* to identify whether the USB tuner is inserted */
   int fd; /* file descriptor of tuner device */
   char devicename[64]; /* device name of tuner used mainly for USB tuner */
}SHIM_RF_FRONTEND;

typedef struct _fe_device
{
    FRONTEND_TYPE_EX    fe_caps;    /* Front end FRONTEND_**/
    ULONG               reserved; /* reserved */
}FE_CAPABILITIES;

typedef struct sat_fe_caps
{
    TUNER_MODE           mode; /* Satellite based TUNER_MODE */
    SAT_MODULATION_CAPS mod; /* from SAT_FRONT_END_CAPS */
    SAT_ROLLOFF_CAPS    rolloff; /* from SAT_FRONT_END_CAPS */
    BOOLEAN                  bLnbVoltage;               /* from CORESetLnbSupportedModesXt */
    BOOLEAN                  bLnbCurrent;                /* from CORESetLnbSupportedModesXt */
    BOOLEAN                  bLnbPulse;   /* from CORESetLnbSupportedModesXt */
    UBYTE               reserved[32];
}SAT_FRONTEND_CAPS;

typedef struct rf_fe_caps
{
   FRONTEND_TYPE_EX    fe_type; /* anyone of FRONTEND_*; it will be used to identify the caps from union */
   ULONG            min_frequency;  /* from CORESetRfRangeXt */
   ULONG            max_frequency;  /* from CORESetRfRangeXt */
   union
   {
    SAT_FRONTEND_CAPS       satCaps;
    CABLE_FRONTEND_CAPS     cableCaps;
    DIGITAL_FRONTEND_CAPSXT   terrCaps;
    UBYTE                   reserved[64];
   }u;
}RF_FE_CAPS;

typedef struct fe_caps
{
   ULONG        fe_types;  /* one or more combination of FRONTEND_TYPE */
   UBYTE        device_no;  /* device number of the tuner */
   UBYTE        numOfCaps;  /* number of tuner Caps included in *pTunerCaps */
   RF_FE_CAPS   *pTunerCaps; /* (numOfCaps * sizeof(RF_FE_CAPS)) shall be allocated to this pointer to retrieve FE caps */
}FRONTEND_CAPABILITIES;

#ifdef FEATURE_DAI_SCD
/** @brief elementaryfiler config params for HDISHIM_DEMUX_OpenConfigEsFilter API. */
typedef struct {
     USHORT tpid;           /* PID to configure in tpidfilter to which esfilter is attached */
     ULONG  buffer_size;    /* size of buffer to configure esfilter with */
} HDISHIM_DEMUX_ESFILTER_PARAMS;

/** @brief tsfilter config params for HDISHIM_DEMUX_OpenConfigTsFilter API. */
typedef struct {
     USHORT tpid;           /* PID to configure in remux device for SCD */
     ULONG  buffer_size;    /* size of buffer to dmx output size */
} HDISHIM_DEMUX_TSFILTER_PARAMS;
#endif  /* FEATURE_DAI_SCD */

HDI_STATUS CORESetRfFrontendCapabilities(DEVICE_NO dev_no,FRONTEND_CAPABILITIES *caps);


HDI_STATUS CORESetDemuxGroupCapabilities(USHORT   num_demux_groups, DEMUX_GROUP_CAPABILITIES  *demux_group_caps);

HDI_STATUS HDISHIM_RequestSectionAcquisitionXt (
                                            DEVICE_NO device_no,
                                            XCONNECTION xconnection,
                                            SECTION_FILTER_PARAMS *filter_params_p,
                                            USHORT  event_qualifier,
                                            TAG request_tag,
                                            TAG  *acquisition_tag_p);

HDI_STATUS HDISHIM_SetPositionForAVSync(XCONNECTION xconnection);


#ifdef FEATURE_DAI_SCD
/* Below SHIM extension APIs are defined to provide direct access to CDI esfilter for
 * components in middleware which are CDI aware and needs to determine buffer size
 * and read strategy depending on the particular data being filtered.
 * Currently these interfaces are used for Smart Content Delivery (SCD) feature which
 * needs to filter very high bitrate private PES data in an efficient manner.
 * These are alternatives to HDIConfigurePesFilterXt and HDIDisablePesFilterXt
 * which support low bitrate data mainly subtitles.
 * We use xconnection as input param since we have demux sharing for SCD and so need
 * to define the owning xconnection for each esfilter.
 * See detailed API documentation with implementation of these functions */
#if !defined (FEATURE_SCD_FROM_REMUX) && !defined (FEATURE_SCD_FROM_LIVE_REMUX)
HDI_STATUS HDISHIM_DEMUX_OpenConfigEsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_ESFILTER_PARAMS *p_esfilter_params,
                                            int *p_esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StartEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StopEsFilter(XCONNECTION xconnection,
                                      int esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_CloseEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd);
#else
HDI_STATUS HDISHIM_DEMUX_OpenConfigTsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_TSFILTER_PARAMS *p_tsfilter_params,
                                            int *p_dmx_output_posix_fd,
                                            int *p_dmx_remux_posix_fd );
HDI_STATUS HDISHIM_DEMUX_RemuxOpen (XCONNECTION xconnection,
                                      int *remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_RemuxClose (int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_AddPid(XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid);
HDI_STATUS HDISHIM_DEMUX_RemovePid(XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid);
HDI_STATUS HDISHIM_DEMUX_StartTsFilter(XCONNECTION xconnection,
                                       int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StopTsFilter(XCONNECTION xconnection,
                                      int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_CloseTsFilter(XCONNECTION xconnection,
                                       int dmx_output_posix_fd,
                                       int dmx_remux_posix_fd,
                                       int scd_pid);
#endif

#endif /* FEATURE_DAI_SCD */

#ifdef FEATURE_DAI_SDK_SWTSP
HDI_STATUS HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (DEVICE_NO vdemux_id,
                                                          int tpid,
                                                          HDISHIM_RECORD_TS_CHANNEL_PID_TYPE pid_type);
BOOLEAN HDISHIM_DEMUX_IsDynamicBaseLineSwitchEnabled (void);
#endif /* FEATURE_DAI_SDK_SWTSP */

#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
void HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(BOOLEAN ca_status);
BOOLEAN HDISHIM_DEMUX_GetSubtitleCAEnableStatus (void);
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */
#endif

