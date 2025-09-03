/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdidemux.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   jhoonshin  $$Date:   Jan 23 2009 11:08:08  $
*
******************************************************************************/

#ifndef _HDIDEMUX_H
#define _HDIDEMUX_H

#define ESD_VIDEO_MPEG1             (0x01)  /* MPEG-1 Video */
#define ESD_VIDEO                   (0x02)  /* MPEG-2 Video */
#define ESD_AUDIO                   (0x04)  /* MPEG 1,2 AUDIO */
#define ESD_SUBTITLE                (0x06)
#define ESD_TELETEXT                (0x07)
#define ESD_DSMCC_OBJ_CAROUSEL      (0x08)
#define ESD_AUDIO_AC3               (0x09)  /* AC3 Audio */
#define ESD_PASSAGE_SUBS_VIDEO      (0x0A)
#define ESD_PASSAGE_INS_VIDEO       (0x0B)
#define ESD_PASSAGE_SUBS_AUDIO      (0x0C)
#define ESD_PASSAGE_INS_AUDIO       (0x0D)
#define ESD_AUDIO_DOLBY_PLUS        (0x0E)  /* Dolby Plus Audio*/
#define ESD_VIDEO_MPEG4             (0x0F)  /* H.264 Video */
#define ESD_AUDIO_MPEG4             (0x10)  /* MPEG4 AAC */
#define ESD_VIDEO_HD                (0x11)  /* MPEG2 HD Video */
#define ESD_VIDEO_MPEG4_HD          (0x12)  /* H.264 HD Video */
#define ESD_AUDIO_MPEG4_HE_AAC      (0x13)  /* MPEG4 HE AAC */
#define ESD_AUDIO_MPEG4_HE_AAC_V2   (0x14)  /* MPEG4 HE AAC V2*/
#define ESD_AUDIO_MPEG2_AAC         (0x15)  /* MPEG2 AAC */
#define ESD_PRIVATE_DATA            (0x16)
#define ESD_VIDEO_MPEG4_P2          (0x17)  /* MPEG4 Part 2 Video */
#define ESD_VIDEO_VC1               (0x18)  /* VC1 Video */
#define ESD_VIDEO_SO_SPARK          (0x19)  /* Sorenson Video */
#define ESD_VIDEO_ON2_VP6           (0x1A)  /* VP6 Video */
#define ESD_VIDEO_YUV422            (0x1B)  /* Raw YUV 422 */
#define ESD_VIDEO_YUV420            (0x1C)  /* Raw YUV 420 */
#define ESD_VIDEO_HEVC              (0x1D)  /* HEVC Video */
#define ESD_AUDIO_DOLBY_TRUE_HD     (0x20)  /* Dolby TrueHD Audio */
#define ESD_AUDIO_WMA9              (0x21)  /* WMA9 or below */
#define ESD_AUDIO_WMA_PRO           (0x22)  /* WMA Pro */
#define ESD_AUDIO_FLAC              (0x23)  /* FLAC */
#define ESD_AUDIO_VORBIS            (0x24)  /* VORBIS */
#define ESD_AUDIO_DTS               (0x25)  /* DTS */
#define ESD_PCR                     (0xFF)
#define ESD_CLEAR_PID               (0xFFFF)

typedef struct es_desc
{
    USHORT      es_pid;
    UBYTE       type;
} ESDESC;


typedef struct pcr
{
    UBYTE pcr_value[5];
} PCR;

typedef struct pts
{
    UBYTE pts_value[5];
} PTS;

typedef enum producer_dev_type
{
    PDT_UNSPECIFIED    = 0,
    PDT_SATFRONTEND    = 1,
    PDT_CABLEFRONTEND  = 2,
    PDT_DTTVFRONTEND   = 3,
    PDT_FILE           = 4,
    PDT_MEMORYFRONTEND = 5,
    PDT_IPFRONTEND     = 6
} PRODUCER_DEV_TYPE;

typedef enum consumer_dev_type
{
    CDT_UNSPECIFIED   = 0,
    CDT_DECODER       = 1,
    CDT_FILE          = 2
} CONSUMER_DEV_TYPE;


typedef enum _usb_cam_option_type
{
    USB_CAM_RECORD    = 0,
    USB_CAM_PLAY      = 1,
} USB_CAM_OPTION_TYPE;

typedef struct demux_capability
{
    ULONG capability;
    UBYTE num_data_filters;
    UBYTE num_section_filters;
} DEMUX_CAPABILITY;


#define DMC_HDRECORD          (0x000001)
#define DMC_HDPLAYBACK        (0x000002)
#define DMC_SECTFILTER        (0x000004)
#define DMC_PIDFILTER         (0x000008)
#define DMC_DESCRAMBLE        (0x000010)
#define DMC_FRONTEND          (0x000020)
#define DMC_DECODER           (0x000040)
#define DMC_HARDWARE_CRC      (0x000080)

#define DMC_SAT_FRONTEND_0    (0x000100)
#define DMC_SAT_FRONTEND_1    (0x000200)
#define DMC_SAT_FRONTEND_2    (0x000400)
#define DMC_SAT_FRONTEND_3    (0x000800)

#define DMC_CABLE_FRONTEND_0  (0x001000)
#define DMC_CABLE_FRONTEND_1  (0x002000)
#define DMC_CABLE_FRONTEND_2  (0x004000)
#define DMC_CABLE_FRONTEND_3  (0x008000)

#define DMC_DTTV_FRONTEND_0   (0x010000)
#define DMC_DTTV_FRONTEND_1   (0x020000)
#define DMC_DTTV_FRONTEND_2   (0x040000)
#define DMC_DTTV_FRONTEND_3   (0x080000)

#define DMC_DECODER_0         (0x100000)
#define DMC_DECODER_1         (0x200000)
#define DMC_DECODER_2         (0x400000)
#define DMC_DECODER_3         (0x800000)

#define DMC_MEMORY_FRONTEND_0 (0x01000000)
#define DMC_MEMORY_FRONTEND_1 (0x02000000)
#define DMC_MEMORY_FRONTEND_2 (0x40000000)
#define DMC_MEMORY_FRONTEND_3 (0x80000000)

#define DMC_IP_FRONTEND_0      (0x04000000)
#define DMC_IP_FRONTEND_1      (0x08000000)
               
#define DMC_SECTFILTER_NEGATIVE (0x10000000)
#define DMC_CLEAR_PID           (0x20000000)

typedef struct decoder_capability
{
    UBYTE capability;
} DECODER_CAPABILITY;

typedef enum scramble_mode
{
    BISS_ENCRYPTION
}SCRAMBLE_MODE;

#define DEC_VIDEO               0x01
#define DEC_AUDIO               0x02
#define DEC_PES_STREAM_DATA     0x04
#define DEC_WST                 0x08

#define NO_PCR                16
#define FILTER_IN_USE         17
#define FILTER_NOT_ALLOCATED  18
#define FILTER_ID_MISMATCH    19
#define COMPONENT_ACTIVE      20


extern HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes);

extern HDI_STATUS CORESetDemuxCapabilitiesXt (DEVICE_NO device_no,
                                              DEMUX_CAPABILITY *capabilties);


extern HDI_STATUS HDIDemuxRouteXt(DEVICE_NO demux_device,
                                  XCONNECTION xconnection,
                                  PRODUCER_DEV_TYPE prod_type,
                                  DEVICE_NO prod_device,
                                  CONSUMER_DEV_TYPE cons_type,
                                  DEVICE_NO cons_device);

extern HDI_STATUS HDIDemuxUnrouteXt(DEVICE_NO demux_device);

extern HDI_STATUS HDISetConsumerPidsXt( DEVICE_NO demux_device,
                                    UBYTE no_components,
                                    ESDESC *pid_list);


extern HDI_STATUS HDIEnablePcrRecoveryXt (DEVICE_NO demux_device);
extern HDI_STATUS HDIDisablePcrRecoveryXt (DEVICE_NO demux_device);
extern HDI_STATUS HDIGetPcrXt (DEVICE_NO demux_device,
                               PCR *pcr_p);

extern HDI_STATUS HDIAllocatePesFilterXt (DEVICE_NO device_no,
                                        UBYTE pes_data_filter_id);

extern HDI_STATUS HDIConfigurePesFilterXt (DEVICE_NO device_no,
                                            UBYTE pes_data_filter_id,
                                            USHORT filter_qualifier,
                                            USHORT pid);

extern HDI_STATUS HDIDisablePesFilterXt (DEVICE_NO device_no,
                                        UBYTE pes_data_filter_id);

extern HDI_STATUS HDIDeallocatePesFilterXt (DEVICE_NO device_no,
                                            UBYTE pes_data_filter_id);

extern HDI_STATUS CORERequestPesTransferXt (DEVICE_NO device_no,
                                             UBYTE pes_data_filter_id,
                                             USHORT filter_qualifier,
                                             USHORT length,
                                             PACKET_TRANSFER_PARAMS *buffer_params_p);

extern HDI_STATUS COREPesTransferredXt (DEVICE_NO device_no,
                                         UBYTE pes_data_filter_id,
                                         USHORT filter_qualifier);

extern HDI_STATUS HDISetEncryptionMode(DEVICE_NO demux_device, SCRAMBLE_MODE mode);

#endif /* #ifndef _HDIDEMUX_H */
