/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : NVRAM memory map
*  File Name        : nvmcore.h
*  Author           : Leslie Durn
*  Originated       : 1st February 1996
*
*  Description      : Define, as much as possible nvram structure
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   prathimak  $$Date:   Jul 25 2007 10:49:14  $
*
******************************************************************************/

#ifndef _INCLUDE_NVMCORE
#define _INCLUDE_NVMCORE

#define LEN_1                   ((USHORT)0x0001)
#define LEN_2                   ((USHORT)0x0002)
#define LEN_3                   ((USHORT)0x0003)
#define LEN_4                   ((USHORT)0x0004)
#define LEN_5                   ((USHORT)0x0005)
#define LEN_6                   ((USHORT)0x0006)
#define LEN_7                   ((USHORT)0x0007)
#define LEN_8                   ((USHORT)0x0008)
#define LEN_9                   ((USHORT)0x0009)
#define LEN_10                  ((USHORT)0x000A)
#define LEN_11                  ((USHORT)0x000B)
#define LEN_12                  ((USHORT)0x000C)
#define LEN_13                  ((USHORT)0x000D)
#define LEN_14                  ((USHORT)0x000E)
#define LEN_15                  ((USHORT)0x000F)

#ifdef UPDATE_FDCA_TO_CORE_NVRAM
/* Below macros are the masks to denote the members of DLD_FDCA structure which
  * are also available in Core NVRAM Area.
  * These masks would be used to pass to WriteFdcaDataToCoreNvramArea() function.
  * The primary intention is that not all projects would require all the data to be written to
  * Core NVRAM area, so whichever parameters are required to written to NVM, those masks
  * can be enabled.
  */
#define FDCA_LNB_MASK                          (0x01)       /* DLD_FDCA.lnb */
#define FDCA_OPERATING_MODE_MASK               (0x02)
#define FDCA_CHANNEL_NUMBER_MASK               (0x04)
#define FDCA_CHANNEL_MODE_MASK                 (0x08)
#define FDCA_525_VIDEO_STD_MASK                (0x10)
#define FDCA_625_VIDEO_STD_MASK                (0x20)

/* Macros for other members of DLD_FDCA structure are also added so that in future, if
  * these members are also added in the Core NVRAM area, it can be used.
  */
#define FDCA_ACTIVATION_BYTE1_MASK      (0x40)
#define FDCA_ACTIVATION_BYTE2_MASK      (0x80)
#define FDCA_REGIOD_ID_MASK             (0x100)
#define FDCA_SW_UPGRADE_VERSION1_MASK   (0x200)
#define FDCA_SW_UPGRADE_VERSION2_MASK   (0x400)
#define FDCA_DELIVERY_DESCRIPTOR_MASK   (0x800)
#define FDCA_VIDEO_STANDARD_MASK        (0x1000)
#define FDCA_AVPORT_MASK                (0x2000)
#define FDCA_HORZ_RESOLUTION_MASK       (0x4000)
#define FDCA_VERT_RESOLUTION_MASK       (0x8000)
#define FDCA_SCAN_RATE_MASK             (0x10000)
#define FDCA_SCAN_MODE_MASK             (0x20000)
#define FDCA_DISEQC_MODE_MASK           (0x40000)
#define FDCA_DISEQC_STR_MASK            (0x80000)

/* For GTV, the Channel nr, channel mode, 525 video std & 625 video std is to written to
  * Core NVRAM area from FDCA structure
  */
#define GTV_MASK (FDCA_CHANNEL_NUMBER_MASK | FDCA_CHANNEL_MODE_MASK |\
                          FDCA_525_VIDEO_STD_MASK | FDCA_625_VIDEO_STD_MASK)

#endif  /* UPDATE_FDCA_TO_CORE_NVRAM */

/*********************** NVRAM OFFSET DEFINITION ******************************************/

#define INVALID_NVM_OFFSET      ((USHORT)0xFFFF)

#define NVRAM_BASE              ((USHORT)0)

/* Foreground download area */
#define NVM_FDCA_BASE           (NVRAM_BASE)

#ifdef ENHANCED_BOOTLOADER

#define NVM_FDCA_LENGTH         ((USHORT)0x100) /* 256 bytes */
#define FDCA_256

#else /* ! ENHANCED_BOOTLOADER */

#ifdef DLD_DISEQC

#define NVM_FDCA_LENGTH         ((USHORT)0x40)  /* 64 bytes */
#define FDCA_64

#else /* ! DLD_DISEQC */

#define NVM_FDCA_LENGTH         ((USHORT)0x20)  /* 32 bytes */
#define FDCA_32

#endif /* DLD_DISEQC */

#endif /* ENHANCED_BOOTLOADER */

/* Background download area */
#define NVM_DCA_BASE            (NVRAM_BASE)
#define NVM_LEN_DCA             ((USHORT)0x0010) /* 16 bytes */
#define NVM_DCA2_BASE           ((NVRAM_BASE) + (NVM_LEN_DCA))
#define NVM_LEN_DCA2            ((USHORT)0x0010) /* 16 bytes */

#define NVM_FIXED_DATA          (NVM_FDCA_BASE + NVM_FDCA_LENGTH)  /* space reserved for dld */
#define NVM_LEN_FIXED_DATA      LEN_1


/********************************************************************
**  WARNING:
**
** When do we require to enable compiler option USE_CORE31_NVRAM_MAP?
**
** In a project,
** Consider a particular box type, which is in market already with
** core3.1 image, If it requires to replace with core4.0 image on
** top of core3.1 image for same box type, then to recover NVRAM
** data, Core4.0 & CASM must be compiled with compiler option
** USE_CORE31_NVRAM_MAP, only for that particular box type alone.
*********************************************************************/

#ifdef USE_CORE31_NVRAM_MAP

/*
 * Added to identify the core NVRAM start address
 * NOTE : there is no NVRAM space allowed here.
 */
#define NVM_CORE_START                          (NVM_FIXED_DATA + NVM_LEN_FIXED_DATA)

#define NVM_LINE_STANDARD                       NVM_CORE_START  /* 1 byte */
#define NVM_LEN_LINE_STANDARD                   LEN_1

#define NVM_LNB_LO                              (NVM_LINE_STANDARD + NVM_LEN_LINE_STANDARD)
#define NVM_LEN_LNB_LO                          LEN_2    /* 2 byte */

#define NVM_LNB_LO2                             (NVM_LNB_LO + NVM_LEN_LNB_LO)
#define NVM_LEN_LNB_LO2                         LEN_2    /* 2 bytes */

#define NVM_LNB_SWITCH_POINT                    (NVM_LNB_LO2 + NVM_LEN_LNB_LO2)
#define NVM_LEN_LNB_SWITCH_POINT                LEN_2      /* 2 bytes */

#define NVM_LNB_POL_MODE                        (NVM_LNB_SWITCH_POINT + NVM_LEN_LNB_SWITCH_POINT)
#define NVM_LEN_LNB_POL_MODE                    LEN_1      /* 1 byte */

#define NVM_POLARISER_HORIZ                     (NVM_LNB_POL_MODE + NVM_LEN_LNB_POL_MODE)
#define NVM_LEN_POLARISER_HORIZ                 LEN_1      /* 1 byte  */

#define NVM_POLARISER_VERT                      (NVM_POLARISER_HORIZ + NVM_LEN_POLARISER_HORIZ)
#define NVM_LEN_POLARISER_VERT                  LEN_1      /* 1 byte  */

#define NVM_LNB_SPECTRUM_INVERT                 (NVM_POLARISER_VERT + NVM_LEN_POLARISER_VERT)
#define NVM_LEN_LNB_SPECTRUM_INVERT             LEN_1      /* 1 byte */

#define NVM_OP_VIDEO_LOSS                       (NVM_LNB_SPECTRUM_INVERT+ NVM_LEN_LNB_SPECTRUM_INVERT)
#define NVM_LEN_OP_VIDEO_LOSS                   LEN_1      /* 1 byte */

#define NVM_MONITOR_TYPE                        (NVM_OP_VIDEO_LOSS + NVM_LEN_OP_VIDEO_LOSS)
#define NVM_LEN_MONITOR_TYPE                    LEN_1      /* 1 byte */

/* DO NOT MOVE THE 625/525 COMP VIDEO AS THE LOCATION IS HARD CODED INTO DOWNBASE CODE */
#define NVM_625_COMP_VIDEO                      (NVM_MONITOR_TYPE + NVM_LEN_MONITOR_TYPE)
#define NVM_LEN_625_COMP_VIDEO                  LEN_1      /* 1 byte */

#define NVM_525_COMP_VIDEO                      (NVM_625_COMP_VIDEO + NVM_LEN_625_COMP_VIDEO)
#define NVM_LEN_525_COMP_VIDEO                  LEN_1      /* 1 byte */

#define NVM_VERSION                             (NVM_525_COMP_VIDEO + NVM_LEN_525_COMP_VIDEO)
#define NVM_LEN_VERSION                         LEN_1      /* 1 byte - NVM programmed OK */

/*#define NVM_RESERVED                          (USHORT)0x0031   1 byte was the single
                                                volume level now available to be reused*/

#define NVM_DLD_STARTUP_OP_MODE                 (NVM_VERSION + NVM_LEN_VERSION)
#define NVM_LEN_DLD_STARTUP_OP_MODE             LEN_1      /* 1 byte - DLD boot up operation mode*/

#define NVM_AUTO_BLEEP_STATUS                   (NVM_DLD_STARTUP_OP_MODE + NVM_LEN_DLD_STARTUP_OP_MODE)
#define NVM_LEN_AUTO_BLEEP_STATUS               LEN_1      /* 1 byte */

#define NVM_UHF_CH                              (NVM_AUTO_BLEEP_STATUS + NVM_LEN_AUTO_BLEEP_STATUS)
#define NVM_LEN_UHF_CH                          LEN_1      /* 1 byte */

#define NVM_VHF_UHF_TYPE                        (NVM_UHF_CH + NVM_LEN_UHF_CH)
#define NVM_LEN_VHF_UHF_TYPE                    LEN_1      /* 1 byte */

#define NVM_AUDIO1                              (NVM_VHF_UHF_TYPE + NVM_LEN_VHF_UHF_TYPE)
#define NVM_LEN_AUDIO1                          LEN_3      /* 3 bytes */

#define NVM_AUDIO2                              (NVM_AUDIO1 + NVM_LEN_AUDIO1)
#define NVM_LEN_AUDIO2                          LEN_3      /* 3 bytes */

#define NVM_AUDIO3                              (NVM_AUDIO2 + NVM_LEN_AUDIO2)
#define NVM_LEN_AUDIO3                          LEN_3      /* 3 bytes */

#define NVM_SUBTITLE_LANG1                      (NVM_AUDIO3 + NVM_LEN_AUDIO3)
#define NVM_LEN_SUBTITLE_LANG1                  LEN_3     /* 3 bytes */

#define NVM_SUBTITLE_LANG2                      (NVM_SUBTITLE_LANG1 + NVM_LEN_SUBTITLE_LANG1)
#define NVM_LEN_SUBTITLE_LANG2                  LEN_3      /* 3 bytes */

#define NVM_SUBTITLE_LANG3                      (NVM_SUBTITLE_LANG2 + NVM_LEN_SUBTITLE_LANG2)
#define NVM_LEN_SUBTITLE_LANG3                  LEN_3      /* 3 bytes */

#define NVM_SUBTITLE_STATUS                     (NVM_SUBTITLE_LANG3 + NVM_LEN_SUBTITLE_LANG3)
#define NVM_LEN_SUBTITLE_STATUS                 LEN_1      /* 1 byte  */

#define NVM_OSD_LANG                            (NVM_SUBTITLE_STATUS + NVM_LEN_SUBTITLE_STATUS)
#define NVM_LEN_OSD_LANG                        LEN_3      /* 3 bytes */

#define NVM_MODEM_PREFIX_NUMBER                 (NVM_OSD_LANG + NVM_LEN_OSD_LANG)
#define NVM_LEN_MODEM_PREFIX_NUMBER             LEN_1     /* 1 Byte */

#define NVM_MODEM_TELEPHONE_NUMBER              (NVM_MODEM_PREFIX_NUMBER + NVM_LEN_MODEM_PREFIX_NUMBER)
#define NVM_LEN_MODEM_TELEPHONE_NUMBER          LEN_10    /* 10 Bytes */

#define NVM_MODEM_PARAMETERS                    (NVM_MODEM_TELEPHONE_NUMBER + NVM_LEN_MODEM_TELEPHONE_NUMBER)
#define NVM_LEN_MODEM_PARAMETERS                LEN_12    /* 12 Bytes */

#define NVM_ANTI_TAPING_PARAMS                  (NVM_MODEM_PARAMETERS + NVM_LEN_MODEM_PARAMETERS)
#define NVM_LEN_ANTI_TAPING_PARAMS              LEN_14    /* 14 bytes */

/* DO NOT MOVE THE BOOT VISION CARRIER AS THE LOCATION IS HARD CODED INTO DOWNBASE CODE */
#define NVM_BOOT_VISION_CARRIER                 (NVM_ANTI_TAPING_PARAMS + NVM_LEN_ANTI_TAPING_PARAMS)
#define NVM_LEN_BOOT_VISION_CARRIER             LEN_4     /* 4 Bytes */

#define NVM_ANTI_TAPING_VERSION                 (NVM_BOOT_VISION_CARRIER + NVM_LEN_BOOT_VISION_CARRIER)
#define NVM_LEN_ANTI_TAPING_VERSION             LEN_1     /* 1 byte */

#define NVM_LEFT_VOLUME_LEVEL                   (NVM_ANTI_TAPING_VERSION + NVM_LEN_ANTI_TAPING_VERSION)
#define NVM_LEN_LEFT_VOLUME_LEVEL               LEN_1      /* 1 byte */

#define NVM_RIGHT_VOLUME_LEVEL                  (NVM_LEFT_VOLUME_LEVEL + NVM_LEN_LEFT_VOLUME_LEVEL)
#define NVM_LEN_RIGHT_VOLUME_LEVEL              LEN_1      /* 1 byte */

#define NVM_FAV_PRIVATE_LEN                     (NVM_RIGHT_VOLUME_LEVEL + NVM_LEN_RIGHT_VOLUME_LEVEL)
#define NVM_LEN_FAV_PRIVATE_LEN                 LEN_1 /* 1 byte */    /* KBR - 10.01.2007 - added */

#define NVM_ANTI_TAPING_PARAMS_EXTRA            (NVM_FAV_PRIVATE_LEN + NVM_LEN_FAV_PRIVATE_LEN)
#define NVM_LEN_ANTI_TAPING_PARAMS_EXTRA        LEN_4        /* 4 Bytes */

#define NVM_SCART_VIDEO_FORMAT                  (NVM_ANTI_TAPING_PARAMS_EXTRA + NVM_LEN_ANTI_TAPING_PARAMS_EXTRA)
#define NVM_LEN_SCART_VIDEO_FORMAT              LEN_1    /* 1 Byte */

#define NVM_UNUSED                              (NVM_SCART_VIDEO_FORMAT + NVM_LEN_SCART_VIDEO_FORMAT)
#define NVM_LEN_UNUSED                          LEN_3    /* corrected from 2 to 3 byte */

#define NVM_FILE_START                          (NVM_UNUSED + NVM_LEN_UNUSED)


/***************************************************************************************
** WARNING
** Unified Core supports both non-XTV & XTV modes.
** So, non-XTV version needs the below dummy name to avoid
** compilation error.
****************************************************************************************/

#define NVM_RECORD_NUM_FAV_AUDIO                INVALID_NVM_OFFSET
#define NVM_LEN_RECORD_NUM_FAV_AUDIO            ((USHORT)0x00)

#define NVM_RECORD_FAV_AUDIO                    INVALID_NVM_OFFSET
#define NVM_LEN_RECORD_FAV_AUDIO                ((USHORT)0x00)

#define NVM_RECORD_NUM_FAV_SUBTITLES            INVALID_NVM_OFFSET
#define NVM_LEN_RECORD_NUM_FAV_SUBTITLES        ((USHORT)0x00)

#define NVM_RECORD_FAV_SUBTITLES                INVALID_NVM_OFFSET
#define NVM_LEN_RECORD_FAV_SUBTITLES            ((USHORT)0x00)

/***********dummy name list ends********************************************************/

#else /* ! USE_CORE31_NVRAM_MAP */

/*
** Added NVM_CORE_START to identify the core NVRAM start address
** NOTE : there is no NVRAM space allocated here.
*/
#define NVM_CORE_START                          (NVM_FIXED_DATA + NVM_LEN_FIXED_DATA)

#define NVM_LINE_STANDARD                       NVM_CORE_START
#define NVM_LEN_LINE_STANDARD                   LEN_1  /* 1 byte */

#define NVM_LNB_LO                              (NVM_LINE_STANDARD + NVM_LEN_LINE_STANDARD)
#define NVM_LEN_LNB_LO                          LEN_2   /* 2 byte */

#define NVM_LNB_LO2                             (NVM_LNB_LO + NVM_LEN_LNB_LO)
#define NVM_LEN_LNB_LO2                         LEN_2   /* 2 byte */

#define NVM_LNB_SWITCH_POINT                    (NVM_LNB_LO2 + NVM_LEN_LNB_LO2)
#define NVM_LEN_LNB_SWITCH_POINT                LEN_2   /* 2 byte */

#define NVM_LNB_POL_MODE                        (NVM_LNB_SWITCH_POINT + NVM_LEN_LNB_SWITCH_POINT)
#define NVM_LEN_LNB_POL_MODE                    LEN_1  /* 1 byte */

#define NVM_POLARISER_HORIZ                     (NVM_LNB_POL_MODE + NVM_LEN_LNB_POL_MODE)
#define NVM_LEN_POLARISER_HORIZ                 LEN_1  /* 1 byte */

#define NVM_POLARISER_VERT                      (NVM_POLARISER_HORIZ + NVM_LEN_POLARISER_HORIZ)
#define NVM_LEN_POLARISER_VERT                  LEN_1  /* 1 byte */

#define NVM_LNB_SPECTRUM_INVERT                 (NVM_POLARISER_VERT + NVM_LEN_POLARISER_VERT)
#define NVM_LEN_LNB_SPECTRUM_INVERT             LEN_1  /* 1 byte */

#define NVM_OP_VIDEO_LOSS                       (NVM_LNB_SPECTRUM_INVERT+ NVM_LEN_LNB_SPECTRUM_INVERT)
#define NVM_LEN_OP_VIDEO_LOSS                   LEN_1  /* 1 byte */

#define NVM_MONITOR_TYPE                        (NVM_OP_VIDEO_LOSS + NVM_LEN_OP_VIDEO_LOSS)
#define NVM_LEN_MONITOR_TYPE                    LEN_1  /* 1 byte */

#define NVM_625_COMP_VIDEO                      (NVM_MONITOR_TYPE + NVM_LEN_MONITOR_TYPE)
#define NVM_LEN_625_COMP_VIDEO                  LEN_1  /* 1 byte */

#define NVM_525_COMP_VIDEO                      (NVM_625_COMP_VIDEO + NVM_LEN_625_COMP_VIDEO)
#define NVM_LEN_525_COMP_VIDEO                  LEN_1  /* 1 byte */

#define NVM_VERSION                             (NVM_525_COMP_VIDEO + NVM_LEN_525_COMP_VIDEO)
#define NVM_LEN_VERSION                         LEN_1  /* 1 byte - NVM programmed OK */

#define NVM_DLD_STARTUP_OP_MODE                 (NVM_VERSION + NVM_LEN_VERSION)
#define NVM_LEN_DLD_STARTUP_OP_MODE             LEN_1  /* 1 byte - DLD boot up operation mode*/

#define NVM_AUTO_BLEEP_STATUS                   (NVM_DLD_STARTUP_OP_MODE + NVM_LEN_DLD_STARTUP_OP_MODE)
#define NVM_LEN_AUTO_BLEEP_STATUS               LEN_1  /* 1 byte */

#define NVM_UHF_CH                              (NVM_AUTO_BLEEP_STATUS + NVM_LEN_AUTO_BLEEP_STATUS)
#define NVM_LEN_UHF_CH                          LEN_1  /* 1 byte */

#define NVM_VHF_UHF_TYPE                        (NVM_UHF_CH + NVM_LEN_UHF_CH)
#define NVM_LEN_VHF_UHF_TYPE                    LEN_1  /* 1 byte */

#define NVM_AUDIO1                              (NVM_VHF_UHF_TYPE + NVM_LEN_VHF_UHF_TYPE)
#define NVM_LEN_AUDIO1                          LEN_3  /* 3 bytes */

#define NVM_AUDIO2                              (NVM_AUDIO1 + NVM_LEN_AUDIO1)
#define NVM_LEN_AUDIO2                          LEN_3  /* 3 bytes */

#define NVM_AUDIO3                              (NVM_AUDIO2 + NVM_LEN_AUDIO2)
#define NVM_LEN_AUDIO3                          LEN_3  /* 3 bytes */

#define NVM_SUBTITLE_LANG1                      (NVM_AUDIO3 + NVM_LEN_AUDIO3)
#define NVM_LEN_SUBTITLE_LANG1                  LEN_3  /* 3 bytes */

#define NVM_SUBTITLE_LANG2                      (NVM_SUBTITLE_LANG1 + NVM_LEN_SUBTITLE_LANG1)
#define NVM_LEN_SUBTITLE_LANG2                  LEN_3  /* 3 bytes */

#define NVM_SUBTITLE_LANG3                      (NVM_SUBTITLE_LANG2 + NVM_LEN_SUBTITLE_LANG2)
#define NVM_LEN_SUBTITLE_LANG3                  LEN_3  /* 3 bytes */

#define NVM_SUBTITLE_STATUS                     (NVM_SUBTITLE_LANG3 + NVM_LEN_SUBTITLE_LANG3)
#define NVM_LEN_SUBTITLE_STATUS                 LEN_1  /* 1 byte  */

#define NVM_OSD_LANG                            (NVM_SUBTITLE_STATUS + NVM_LEN_SUBTITLE_STATUS)
#define NVM_LEN_OSD_LANG                        LEN_3  /* 3 bytes */

#define NVM_MODEM_PREFIX_NUMBER                 (NVM_OSD_LANG + NVM_LEN_OSD_LANG)
#define NVM_LEN_MODEM_PREFIX_NUMBER             LEN_1  /* 1 byte  */

#define NVM_MODEM_TELEPHONE_NUMBER              (NVM_MODEM_PREFIX_NUMBER + NVM_LEN_MODEM_PREFIX_NUMBER)
#define NVM_LEN_MODEM_TELEPHONE_NUMBER          LEN_10 /* 10 Bytes */

#define NVM_MODEM_PARAMETERS                    (NVM_MODEM_TELEPHONE_NUMBER + NVM_LEN_MODEM_TELEPHONE_NUMBER)
#define NVM_LEN_MODEM_PARAMETERS                LEN_12 /* 12 Bytes */

#define NVM_BOOT_VISION_CARRIER                 (NVM_MODEM_PARAMETERS + NVM_LEN_MODEM_PARAMETERS)
#define NVM_LEN_BOOT_VISION_CARRIER             LEN_4 /* 4 Bytes */

#define NVM_ANTI_TAPING_PARAMS                  (NVM_BOOT_VISION_CARRIER + NVM_LEN_BOOT_VISION_CARRIER)
#define NVM_LEN_ANTI_TAPING_PARAMS              LEN_14 /* 14 bytes */

#define NVM_ANTI_TAPING_VERSION                 (NVM_ANTI_TAPING_PARAMS + NVM_LEN_ANTI_TAPING_PARAMS)
#define NVM_LEN_ANTI_TAPING_VERSION             LEN_1  /* 1 byte  */

#define NVM_ANTI_TAPING_PARAMS_EXTRA            (NVM_ANTI_TAPING_VERSION + NVM_LEN_ANTI_TAPING_VERSION)
#define NVM_LEN_ANTI_TAPING_PARAMS_EXTRA        LEN_4 /* 4 Bytes */

#define NVM_LEFT_VOLUME_LEVEL                   (NVM_ANTI_TAPING_PARAMS_EXTRA + NVM_LEN_ANTI_TAPING_PARAMS_EXTRA)
#define NVM_LEN_LEFT_VOLUME_LEVEL               LEN_1  /* 1 byte  */

#define NVM_RIGHT_VOLUME_LEVEL                  (NVM_LEFT_VOLUME_LEVEL + NVM_LEN_LEFT_VOLUME_LEVEL)
#define NVM_LEN_RIGHT_VOLUME_LEVEL              LEN_1  /* 1 byte  */

#define NVM_SCART_VIDEO_FORMAT                  (NVM_RIGHT_VOLUME_LEVEL + NVM_LEN_RIGHT_VOLUME_LEVEL)
#define NVM_LEN_SCART_VIDEO_FORMAT              LEN_1  /* 1 byte  */

#define NVM_RECORD_NUM_FAV_AUDIO                (NVM_SCART_VIDEO_FORMAT + NVM_LEN_SCART_VIDEO_FORMAT)
#define NVM_LEN_RECORD_NUM_FAV_AUDIO            LEN_1  /* 1 byte  */

#define NVM_RECORD_FAV_AUDIO                    (NVM_RECORD_NUM_FAV_AUDIO + NVM_LEN_RECORD_NUM_FAV_AUDIO)
#define NVM_LEN_RECORD_FAV_AUDIO                LEN_15  /* 5lang * 3char = 15Bytes */

#define NVM_RECORD_NUM_FAV_SUBTITLES            (NVM_RECORD_FAV_AUDIO + NVM_LEN_RECORD_FAV_AUDIO)
#define NVM_LEN_RECORD_NUM_FAV_SUBTITLES        LEN_1  /* 1 byte  */

#define NVM_RECORD_FAV_SUBTITLES                (NVM_RECORD_NUM_FAV_SUBTITLES + NVM_LEN_RECORD_NUM_FAV_SUBTITLES)
#define NVM_LEN_RECORD_FAV_SUBTITLES            LEN_15  /* 5lang * 3char = 15Bytes */

#define NVM_FILE_START                          (NVM_RECORD_FAV_SUBTITLES + NVM_LEN_RECORD_FAV_SUBTITLES)   /* First not-used position */

#endif /* USE_CORE31_NVRAM_MAP */

#endif /* ! _INCLUDE_NVMCORE */

