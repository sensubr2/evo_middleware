/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : Download
*  File Name        : dldevent.h
*  Author           : J L Cunningham
*  Originated       : 22/01/96 17:49:15
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   prathimak  $$Date:   Jul 25 2007 10:47:58  $
*
******************************************************************************/

#ifndef _DLDEVENT_H
#define _DLDEVENT_H

#define DLD_EV_OFFSET                   (0x58000000UL)
#define DLD_EV_STATUS_OFFSET            (0x5800) /* max 16 event status codes */
                                        /* DLD_STATUS_OFFSET starts at 0x5810 */
/* download pmt status event */
#define DLD_EV_DLD_SERVICE_STATUS       (DLD_EV_OFFSET + 0x00)

/* download pmt status */
#define DLD_SERVICE_NEW_VERSION         (DLD_EV_STATUS_OFFSET + 0x00)
#define DLD_SERVICE_UNAVAILABLE         (DLD_EV_STATUS_OFFSET + 0x01)

typedef struct
{
    USHORT service_id;
    STATUS dld_status;
} DLD_PL_DLD_SERVICE_STATUS;

/* download cds status event */
#define DLD_EV_CDT_SECTION_STATUS       (DLD_EV_OFFSET + 0x10)

/* download cds status */
#define CDS_NEW_VERSION                 (DLD_EV_STATUS_OFFSET + 0x02)
#define CDS_UNAVAILABLE                 (DLD_EV_STATUS_OFFSET + 0x03)

typedef struct
{
    USHORT code_id;
    UBYTE section_number;
    STATUS cds_status;
} DLD_PL_CDT_SECTION_STATUS;

/* Verifier to dld DLD_EV_OFFSET + 0x90 - DLD_EV_OFFSET + 0x9f defd in dld_emm.h */

/* Api to dld DLD_EV_OFFSET + 0xa0 - DLD_EV_OFFSET + 0xaf */
#define DLD_EV_PERMISSION_GRANTED       (DLD_EV_OFFSET + 0xa0)

/* Count down to activation of FDLD elapsed*/
#define DLD_EV_TIMER_ELAPSED            (DLD_EV_OFFSET + 0x20)

/* Box standby mode change during count down to FDLD activation*/
#define DLD_EV_NEW_STANDBY_MODE         (DLD_EV_OFFSET + 0x30)

typedef struct
{
    OPERATING_MODES mode;
} DLD_PL_NEW_STANDBY_MODE;

/* Lnb Config changed */
#define DLD_EV_NEW_LNB_CONFIG              (DLD_EV_OFFSET + 0x40)

typedef struct
{
    LNB_CONFIG lnb;
} DLD_PL_NEW_LNB_CONFIG;

/* Composite video standard changed */
#define DLD_EV_NEW_625_COMP_STD         (DLD_EV_OFFSET + 0x41)
#define DLD_EV_NEW_525_COMP_STD         (DLD_EV_OFFSET + 0x42)

typedef struct
{
    UBYTE composite_standard;
} DLD_PL_NEW_COMP_STD;

/* Channel mode changed */
#define DLD_EV_NEW_CHANNEL_MODE         (DLD_EV_OFFSET + 0x43)

typedef struct
{
    UBYTE channel_mode;
} DLD_PL_NEW_CHANNEL_MODE;

/* Channel number changed */
#define DLD_EV_NEW_CHANNEL_NUMBER       (DLD_EV_OFFSET + 0x44)

typedef struct
{
    UBYTE channel_number;
} DLD_PL_NEW_CHANNEL_NUMBER;

/* Delivery descrtiptor number changed */
#define DLD_EV_NEW_DELIVERY_DESC        (DLD_EV_OFFSET + 0xa1)

typedef struct dld_pl_new_delivery_desc
{
    void* new_deliv_desc_tag;
} DLD_PL_NEW_DELIVERY_DESC;


/* NIT arrived */
#define DLD_EV_NEW_NIT                   (DLD_EV_OFFSET + 0xa2)

typedef struct
{
    USHORT          network_id;         /* network id for which box received the NIT */
    DELIVERY_DESC   delivery;           /* delivery desc in which new NIT received */
} DLD_PL_NEW_NIT;

typedef struct
{
    USHORT horz_resolution;
    USHORT vert_resolution;
    UBYTE  scan_mode;
    USHORT scan_rate;
    UBYTE  av_port;
} DLD_PL_NEW_RESOLUTION;

#define DLD_EV_NEW_RESOLUTION                   (DLD_EV_OFFSET + 0xa3)

typedef struct
{
   USHORT region_id;
} DLD_PL_NEW_REGION_ID;

#define DLD_EV_NEW_REGION_ID                   (DLD_EV_OFFSET + 0xa4)

typedef struct
{
   USHORT user_band;
   ULONG user_band_freq;
} DLD_PL_NEW_SATCR_PARAMS;

#define DLD_EV_NEW_SATCR_PARAMS                   (DLD_EV_OFFSET + 0xa5)

typedef struct
{
   UBYTE diseqc_mode;
}DLD_PL_DISEQC_SWITCH_MODE_PARAMS;

#define DLD_EV_DISEQC_SWITCH_MODE_PARAMS       			(DLD_EV_OFFSET + 0xa6)

typedef struct
{
    UBYTE diseqc_port;
    UBYTE polarisation;
    UBYTE lnb_band_selection;
}DLD_PL_DISEQC_CMD_PARAMS;

#define DLD_EV_DISEQC_CMD_PARAMS					(DLD_EV_OFFSET + 0xa7)

typedef struct
{
    USHORT     sw_version_to_download;
    UBYTE 	   sw_dwld_type;
    UBYTE	   reserved;
}DLD_PL_IMMEDIATE;

#define DLD_EV_IMMEDIATE							(DLD_EV_OFFSET + 0xa8)

#define DLD_EV_NEW_CONFIG_DOC					    (DLD_EV_OFFSET + 0xa9)
/* Fn prototype to determine dld mode*/
extern BOOLEAN ForegroundDownloadMode(void);

#define DLD_EV_NEW_BAT                              (DLD_EV_OFFSET + 0xaa)

typedef struct
{
    USHORT bouquet_id;
}DLD_PL_NEW_BAT;

#define DLD_EV_FRONT_END_LOCKED                     (DLD_EV_OFFSET + 0xab)

typedef struct
{
    DELIVERY_DESC delivery;
}DLD_PL_FRONT_END_LOCKED;

#define DLD_EV_FRONT_END_NOT_LOCKED                 (DLD_EV_OFFSET + 0xac)

#define DLD_EV_UPDATE_DLD_TUNING_TABLE              (DLD_EV_OFFSET + 0xad)

#define DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE         (DLD_EV_OFFSET + 0xae)

#define DLD_EV_SET_DELIVERY_TYPE                    (DLD_EV_OFFSET + 0xaf)

typedef struct
{
    void* delivery_desc_tag;
}DLD_PL_NEW_DELIVERY_TYPE;

/*CQ 856558:Event for setting the best freq in FDCA*/
#define DLD_EV_UPDATE_MFN_BEST_FREQ                 (DLD_EV_OFFSET + 0xb0)

typedef struct
{
   ULONG mfn_best_freq;
}DLD_PL_MFN_BEST_FREQ;


/* CQ1459580: Event to support Sync posting in DLD task */
#define DLD_EV_SYNC_RETURN                          (DLD_EV_OFFSET + 0xb1)
typedef struct
{
    STATUS status;
} DLD_PL_SYNC_RETURN;

/* ULive01505101 - Supporting IP multicast software download through OCT */
#define DLD_EV_NEW_OCT                              (DLD_EV_OFFSET + 0xb2)

#ifdef ENABLE_FTM_SUPPORT
typedef struct
{
    UBYTE port_number;
}DLD_PL_FTM_CMD_PARAMS;

#define DLD_EV_FTM_CMD_PARAMS					    (DLD_EV_OFFSET + 0xb3)
#endif

/* Added for updating MoCA params */
typedef struct
{
    FDCA_MOCA fdca_moca_params;
}DLD_PL_MoCA_UPDATE_PARAMS;

#define DLD_EV_MoCA_UPDATE_PARAMS                   (DLD_EV_OFFSET + 0xb4)


/* Lnb Config Ex changed */
#define DLD_EV_NEW_LNB_CONFIG_EX                    (DLD_EV_OFFSET + 0xb5)

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#define DLD_EV_NULL_CONSUMER_UPDATE                 (DLD_EV_OFFSET + 0xb6)
#define DLD_EV_START_IPC_SOFTWARE_DOWNLOAD          (DLD_EV_OFFSET + 0xb7)
#define DLD_EV_MHC_AC_ACQUIRED                      (DLD_EV_OFFSET + 0xb8)
#define DLD_EV_MHC_MODULE_ACQUIRED                  (DLD_EV_OFFSET + 0xb9)
#define DLD_EV_MHC_RETRY_MODULE_ACQUISITION         (DLD_EV_OFFSET + 0xba)
#define DLD_EV_HDD_READY                            (DLD_EV_OFFSET + 0xbb)
#endif

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
#define DLD_EV_NEW_IPC_SOFTWARE_DOWNLOAD            (DLD_EV_OFFSET + 0xbc)
#endif

typedef struct
{
    LNB_CONFIG_EX lnb_ex;
} DLD_PL_NEW_LNB_CONFIG_EX;

#define DLD_EV_WIFI_PARAMETERS                      (DLD_EV_OFFSET + 0xbd)

#define DLD_EV_INITIATE_DOWNLOAD                    (DLD_EV_OFFSET + 0xbe)

#define DLD_EV_CANCEL_DOWNLOAD                      (DLD_EV_OFFSET + 0xbf)

typedef struct
{
    PERSISTENT_DOWNLOAD_EMM_INFO emm_params;
}DLD_PL_PERSISTENT_DOWNLOAD;

#define DLD_EV_PERSISTENT_DOWNLOAD                 (DLD_EV_OFFSET + 0xc0)

#endif /* ! _DLDEVENT_H */

