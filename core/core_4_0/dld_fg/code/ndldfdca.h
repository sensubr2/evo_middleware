/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : DLD
*  File Name        : NDLDFDCA.H
*  Author           : Paul Gallienne
*  Originated       : FDLDFDCA.H
*
*  Description      : Foreground Download Configuration Area (FDCA).
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   prathimak  $$Date:   Jul 31 2007 15:30:48  $
*
******************************************************************************/

#ifndef NDLDFDCA_INCLUDED
#define NDLDFDCA_INCLUDED

/* Activation byte = Activation Control (MSN) | Activation Initiator (LSN) */
#define ACTIVATION_CONTROL_MASK (0xF0)
#define ACTIVATION_INIT_MASK    (0x0F)

/* Activation Control (MSN) */
#define DLD_NO_ACTIVATE_DLD     (0x10) /* Start from flash */
#define DLD_ACTIVATE_DLD        (0x60) /* Foreground download */
/* 0x00, 0x20-0x50, 0x70-0xF0 reserved */

/* Activation Initiator (LSN) */
#define DLD_INIT_NONE           (0x07)
#define DLD_INIT_AUTO           (0x08)
#define DLD_INIT_MANUAL         (0x09)
#define DLD_INIT_FORCED_NORMAL  (0x0a)
#define DLD_INIT_APP_NORMAL     (0x0b)
#define DLD_INIT_FORCED_STANDBY (0x0c)
#define DLD_INIT_APP_STANDBY    (0x0d)
/* 0x00-0x06, 0x0e-0x0f reserved */

/* FDCA defines */
#define RESET_ACTIVATION_BYTE        (DLD_NO_ACTIVATE_DLD | DLD_INIT_NONE)
#define MAX_FDCA_READ_WRITE_ATTEMPTS (3)
#define DEFAULT_FDCA_BYTE            (0xFF)
#define DISEQC_SIZE                  (32)
#define NETWORK_CONFIGURATION_SIZE   (128)
#ifndef ENABLE_BSLCOMM_DEVICE_SUPPORT
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
#define FDCA_NDS_RESERVED            (92)
#else
#define FDCA_NDS_RESERVED            (93)
#endif
#else
#define FDCA_NDS_TUNING_EXT_LENGTH   (84)
#define FDCA_NDS_RESERVED2_SIZE      (8)
#define FDCA_NDS_RESERVED3_SIZE      (49)
#define FDCA_NDS_RESERVED            FDCA_NDS_RESERVED2_SIZE + FDCA_NDS_RESERVED3_SIZE
#define FDCA_DOWNLOAD_STATUS_SIZE    (6)
#endif
#define ROLL_OFF_AUTO                (3)

/*
** Values are with respect to foreground download document STA - 7950
** not w.r.t DVB standard
*/
#define FD_QPSK       (1)
#define FD_BPSK       (2)
#define FD_SAT_8PSK   (3)
#define FD_SAT_16PSK  (4)
#define FD_SAT_32PSK  (5)

/* BPSK Spectrum type */
#define FD_BPSK_NON_INVERTED (0)
#define FD_BPSK_INVERTED     (1)


/* Diseqc Mode */
#define FD_NONE                 (0)
#define FD_DISEQC               (1)
#define FD_SATCR                (2)
#define FD_SWM                  (3)
#define FD_SATCR_EN50607        (4)


/* Delivery tag */
#define FD_DELIVERY_TAG_SATELLITE    (0)
#define FD_DELIVERY_TAG_CABLE        (1)
#define FD_DELIVERY_TAG_TERRESTRIAL  (2)
#define FD_DELIVERY_TAG_IPTV         (3)
#define FD_DELIVERY_TAG_IP_MULTICAST (4)
#define FD_DELIVERY_TAG_IMLM         (5)
#define FD_DELIVERY_TAG_TFTP         (6)
#define FD_DELIVERY_TAG_SATELLITE_EX (7)
#define FD_DELIVERY_TAG_IP_UNICAST   (8)

/* Terrestrial modulation systems*/
#define FD_MODULATION_SYSTEM_TYPE_DVB_T             (0)
#define FD_MODULATION_SYSTEM_TYPE_DVB_T2            (1)

/* IP Network Delivery Types */
#define FD_IP_NETWORK_DELIVERY_TYPE_UNICAST   (0)
#define FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST (1)

#define DLD_TFTP_FILENAME_LEN (32)
#define IPV4_PADDING_BYTES (12)
#define IPV4_ADDR_LENGTH (4)
#define IPV6_ADDR_LENGTH (16)
#define FDCA_START_OFFSET_IN_FLASH_HEADER  (4)

/*
There is a checkin April 22 2020 >> https://gerrit-bgl01.synamedia.com/c/core_4_0/+/77376
Which introduced two struct variable DLD_UNICAST_URL_LENGTH and DLD_UNICAST_URL_OPTION_LENGTH.
This is not used in TATASKY. This is causing a regresion in TATA.
As the size is more hence there is a stack corrouption in ASLAN TATAboxes.
So we are making it less in TATASKY ASLAN box
*/
#ifndef DLD_UNICAST_URL_LENGTH
#define DLD_UNICAST_URL_LENGTH (1536)
#endif

#ifndef DLD_UNICAST_URL_OPTION_LENGTH
#define DLD_UNICAST_URL_OPTION_LENGTH (2558)
#endif


#ifdef HYBRID_FDCA_USED

#ifndef HYBRID_FDCA_COMBINATION
#define HYBRID_FDCA_COMBINATION (0)
#endif /* HYBRID_FDCA_COMBINATION */

/*  In FDCA, 104 bytes will be reserved for delivery descriptors,
    sat/cable/terrestrial can use 20 bytes each, ip-multicast can use
    36 bytes, hence in case of hybrid, maximum 5 types delivery descriptors
    can be accommodated.Currently we support only 2 delivery descriptors */
/* Dont touch this unless understanding HYBRID_FDCA_COMBINATION */
#define MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA  (2)

#define TOTAL_SIZE_ALLOTED_IN_FDCA_FOR_TUNING_PARAMETERS    (104)

#define FDCA_DELIVERY_SATELLITE_BIT_MASK            (0x01)
#define FDCA_DELIVERY_CABLE_BIT_MASK                (0x02)
#define FDCA_DELIVERY_TERRESTRIAL_BIT_MASK          (0x04)
#define FDCA_DELIVERY_IPTV_BIT_MASK                 (0x08)
#define FDCA_DELIVERY_IP_MULTICAST_BIT_MASK         (0x10)
#define FDCA_DELIVERY_IMLM_BIT_MASK                 (0x20)
#define FDCA_DELIVERY_TFTP_BIT_MASK                 (0x40)

#endif /* HYBRID_FDCA_USED */

/* MoCA Frequency mask */
#define FDCA_MOCA_FREQUENCY_A1_875MHz_MASK          (0x00000002)
#define FDCA_MOCA_FREQUENCY_B1_900MHz_MASK          (0x00000004)
#define FDCA_MOCA_FREQUENCY_C1_925MHz_MASK          (0x00000008)
#define FDCA_MOCA_FREQUENCY_C2_950MHz_MASK          (0x00000010)
#define FDCA_MOCA_FREQUENCY_C3_975MHz_MASK          (0x00000020)
#define FDCA_MOCA_FREQUENCY_C4_1000MHz_MASK         (0x00000040)
#define FDCA_MOCA_FREQUENCY_D1_1150MHz_MASK         (0x00000080)
#define FDCA_MOCA_FREQUENCY_D2_1200MHz_MASK         (0x00000100)
#define FDCA_MOCA_FREQUENCY_D3_1250MHz_MASK         (0x00000200)
#define FDCA_MOCA_FREQUENCY_D4_1300MHz_MASK         (0x00000400)
#define FDCA_MOCA_FREQUENCY_D5_1350MHz_MASK         (0x00000800)
#define FDCA_MOCA_FREQUENCY_D6_1400MHz_MASK         (0x00001000)
#define FDCA_MOCA_FREQUENCY_D7_1450MHz_MASK         (0x00002000)
#define FDCA_MOCA_FREQUENCY_D8_1500MHz_MASK         (0x00004000)
#define FDCA_MOCA_FREQUENCY_E1_500MHz_MASK          (0x00008000)
#define FDCA_MOCA_FREQUENCY_E2_525MHz_MASK          (0x00010000)
#define FDCA_MOCA_FREQUENCY_E3_550MHz_MASK          (0x00020000)
#define FDCA_MOCA_FREQUENCY_E4_575MHz_MASK          (0x00040000)
#define FDCA_MOCA_FREQUENCY_E5_600MHz_MASK          (0x00080000)
#define FDCA_MOCA_FREQUENCY_AUTO_BAND_D_MASK        (0x00800000)
#define FDCA_MOCA_FREQUENCY_AUTO_BAND_E_MASK        (0x01000000)

/*MOCA configuration defines */
#define FDCA_MOCA_UPDATE_PARAMS_OFFSET              (26)

/*! LNB Tone mode (in FDCA)*/
typedef enum lnb_tone_mode
{
    LNB_TONE_MODE_AUTO,
    LNB_TONE_MODE_22KHZ_ON,
    LNB_TONE_MODE_22KHZ_OFF
} LNB_TONE_MODE;

typedef struct dld_tftp_delivery
{
    UBYTE filename[DLD_TFTP_FILENAME_LEN];
    UBYTE ip_address_type;
    union
    {
        UBYTE ip_v4_address[IPV4_ADDR_LENGTH];
        UBYTE ip_v6_address[IPV6_ADDR_LENGTH];
    }tftp_server_address;
    USHORT  port_no;
    UBYTE time_out;
    UBYTE  retries;
}DLD_TFTP_DELIVERY;

typedef struct dld_multicast_delivery
{
    USHORT port_no;
    UBYTE   ip_address_type;
    UBYTE  download_time_out;
    union
    {
        UBYTE ip_v4_address[IPV4_ADDR_LENGTH];
        UBYTE ip_v6_address[IPV6_ADDR_LENGTH];
    }multicast_group_address;
    union
    {
        UBYTE ip_v4_address[IPV4_ADDR_LENGTH];
        UBYTE ip_v6_address[IPV6_ADDR_LENGTH];
    }source_ip_address;
}DLD_MULTICAST_DELIVERY;

typedef struct dld_unicast_delivery
{
    UBYTE unicast_dld_url[DLD_UNICAST_URL_LENGTH];
    UBYTE unicast_dld_url_option[DLD_UNICAST_URL_OPTION_LENGTH];
}DLD_UNICAST_DELIVERY;

typedef struct dld_ip_delivery
{
    UBYTE ip_nw_delivery_type;
    DLD_MULTICAST_DELIVERY multicast_delivery;
    DLD_TFTP_DELIVERY tftp_delivery;
    DLD_UNICAST_DELIVERY unicast_delivery;
}DLD_IP_DELIVERY;

typedef struct dld_terrestrial_delivery
{
    uint32_t frequency;
    UBYTE bandwidth;
    UBYTE hierarchy_info;
    UBYTE code_rate_lo;
    UBYTE code_rate_hi;
    UBYTE constellation;
    UBYTE guard_interval;
    UBYTE transmission_mode;
    UBYTE other_frequency_flag;
    UBYTE modulation_system;
    UBYTE plp_id;
    UBYTE signalling_format;
}DLD_TERRESTRIAL_DELIVERY;

typedef struct
{
    UBYTE tag;
    union
    {
        SATELLITE_DELIVERY satellite;
        CABLE_DELIVERY cable;
        DLD_TERRESTRIAL_DELIVERY terrestrial;
        ANALOGUE_CABLE_DELIVERY analogue_cable;
        DLD_IP_DELIVERY     ip;
        DLD_TFTP_DELIVERY tftp;
    } network;
} DLD_DELIVERY_DESC;


/* 
  * Brief  on DLD_LNB Config 
  * The sw_point member is removed and is not compared.
  * Refer CQ ULive02381954 for more details.
  * This sw_point is not used in the FDCAwrite or FDCAread. 
  */
typedef struct
{
    USHORT lo1;                 /* in MHz */
    USHORT lo2;                 /* higher frequency when tone enabled */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
    USHORT switch_point;
    UBYTE  tone_mode;
    USHORT orbital_position;
    UBYTE  west_east_flag;
    UBYTE  reserved;
} DLD_LNB_CONFIG;


/* Main FDCA structure */
typedef struct dld_fdca {
    UBYTE            version_number;
    UBYTE            activation_byte_loader1;
    UBYTE            activation_byte_loader2;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    UBYTE            generic_configuration_byte;
#endif
    UBYTE            reserved1;
    USHORT           region_id;
    OPERATING_MODES  sys_op_mode;
    USHORT           sw_upgrade_version_loader1;
    USHORT           sw_upgrade_version_loader2;
    DLD_LNB_CONFIG       lnb;
#ifdef HYBRID_FDCA_USED
    DLD_DELIVERY_DESC    delivery[MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA];
#else /* HYBRID_FDCA_USED */
    DLD_DELIVERY_DESC    delivery;
#endif /* HYBRID_FDCA_USED */
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    UBYTE            tuning_ext[FDCA_NDS_TUNING_EXT_LENGTH];
#endif
    UBYTE            video_std;
    UBYTE            video_std_525;
    UBYTE            video_std_625;
    CHANNEL_MODE     channel_mode;
    UBYTE            channel_number;
    UBYTE            av_port;
    USHORT           horz_resolution;
    USHORT           vert_resolution;
    USHORT           scan_rate;
    UBYTE            scan_mode;
    UBYTE            diseqc_mode;
    UBYTE            diseqc_str[DISEQC_SIZE];
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    UBYTE            application_id;
#endif
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    UBYTE            reserved2[FDCA_NDS_RESERVED2_SIZE];
    UBYTE            activation_byte_loader3;
    USHORT           sw_upgrade_version_loader3;
    UBYTE            activation_byte_loader4;
    USHORT           sw_upgrade_version_loader4;
    UBYTE            activation_byte_loader5;
    USHORT           sw_upgrade_version_loader5;
    UBYTE            activation_byte_loader6;
    USHORT           sw_upgrade_version_loader6;
    UBYTE            download_status[FDCA_DOWNLOAD_STATUS_SIZE];
    UBYTE            installation_mode;
    UBYTE            network_configuration[NETWORK_CONFIGURATION_SIZE];
    UBYTE            reserved3[FDCA_NDS_RESERVED3_SIZE];
    uint32_t         next_extension_offset;
#else
    UBYTE            reserved2[FDCA_NDS_RESERVED];
#endif
    uint32_t            crc;
} DLD_FDCA;



extern STATUS ReadFdca(DLD_FDCA *fdca);
extern STATUS WriteFdca(DLD_FDCA *fdca);
extern void BytesToFdca(UBYTE *ptr_fdca, DLD_FDCA *dld_fdca, USHORT *bytes_used);
extern void FdcaToBytes(DLD_FDCA *dld_fdca, UBYTE *ptr_fdca, USHORT *bytes_used);
BOOLEAN IsFlashHeaderFdcaValid(UBYTE *ptr_fdca, uint32_t fh_fdca_crc);

#ifdef CORE_DLD_DBG
void PrintBslcommFDCAStructure(void);
#endif

#ifndef HYBRID_FDCA_USED
STATUS WriteFdca_SuperLNB(DLD_FDCA *fdca);
#endif

#endif /* #ifndef NDLDFCDA_INCLUDED */

