/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for common IOCTL definitions.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_COMMONIOCTL_H__
#define __NDS_CDI_COMMONIOCTL_H__

/* The following header contains the platform IOCTL definitions and macros
   that need to be defined in order for the CDI headers to be used.
   The rest of this header checks that the platform header has been fully
   defined.
*/
#include CDI_IOCTL_DEFINITIONS

/* An invalid ID that can be detected, but which will not stop compilation
   unless __NDS_CDI_STRICT_IOCTL is defined */

#define CDI_INVALID_ID (0x00)

/* IOCTL device ids and functionality that must be defined by
   the platform IOCTL header file.
*/
/* LNB chapter devices. */
#ifndef CDI_LNB_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_LNB_ID not defined.
#else
#define CDI_LNB_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_LNB_BASE        (0x00U)

/* Front end chapter devices. */
#ifndef CDI_FE_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_FE_ID not defined.
#else
#define CDI_FE_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_TUNER_BASE      (0x00U)
#define CDI_DEV_DIGIT_BASE      (0x10U)
#define CDI_DEV_MPGENC_BASE     (0x20U)
/* 0x30-0x4F are reserved for customer supplement. */
#define CDI_DEV_IPFE_BASE       (0x50U)
/* 0x5B-0x6F are reserved for tuner extensions. */
#define CDI_DEV_IPDGR_BASE      (0x70U)
/* 0x90-0x9F are reserved for tuner extensions. */
#define CDI_DEV_MUX_BASE        (0xA0U)

/* Demux chapter devices. */
#ifndef CDI_DEMUX_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_DEMUX_ID not defined.
#else
#define CDI_DEMUX_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_DMXCOM_BASE     (0x00U)
#define CDI_DEV_DMXCTRL_BASE    (0x18U)
/* 0x1C-0x1D are reserved for VG supplement.   */
/* 0x1E-0x1F are reserved for expansion of the Demux Control device */
#define CDI_DEV_DMXTSCH_BASE    (0x20U)
#define CDI_DEV_DMXTPFLT_BASE   (0x28U)
#define CDI_DEV_DMXDESC_BASE    (0x30U)
/* 0x34-0x37 are reserved for VG supplement.   */
#define CDI_DEV_DMXELFLT_BASE   (0x38U)
#define CDI_DEV_DMXSEFLT_BASE   (0x40U)
#define CDI_DEV_DMXCLFLT_BASE   (0x48U)
#define CDI_DEV_DMXRMX_BASE     (0x50U)
#define CDI_DEV_DMXINP_BASE     (0x58U)
#define CDI_DEV_DMXOUTP_BASE    (0x60U)
/* 0x70-0x7F are reserved for RASP supplement. */
/* 0x80-0x9F are reserved for VG supplement.   */
/* 0xA0-0xC7 are reserved for customer supplement.  */
/* 0xC8-0xCF are reserved for RASP supplement. */
#define CDI_DEV_DMXCHINP_BASE   (0xD0U)
/* 0xF0-0xFF are reserved for VG supplement.   */

/* Secondary scrambling chapter devices. */
#ifndef CDI_SECSCRAM_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_SECSCRAM_ID not defined.
#else
#define CDI_SECSCRAM_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_SSCTRL_BASE     (0x00U)
#define CDI_DEV_SSCHAN_BASE     (0x10U)

#define CDI_DEV_CRYPTODMA_BASE (0x20U)

#define CDI_DEV_CMTCONTROL_BASE   (0x30U)
/* 0x38-0x3F are reserved for NSK supplement.   */
#define CDI_DEV_CMGROUP_BASE    (0x40U)
/* 0x48-0x4F are reserved for NSK supplement.   */

#define CDI_DEV_CMCHANNEL_BASE    (0x50U)
/* 0x58-0x5F are reserved for NSK supplement.   */
#define CDI_DEV_TPIDPROXY_BASE     (0x60U)
/* 0x68-0x6F are reserved for NSK supplement.   */

#define CDI_DEV_M2MGROUP_BASE  (0x70U)
/* 0x78-0x7F are reserved for NSK supplement.   */
#define CDI_DEV_M2MCHANNEL_BASE (0x80U)
/* 0x88-0x8F are reserved for NSK supplement.   */

#define CDI_DEV_OTP_BASE (0x90U)
/* 0x98-0x9F are reserved for NSK supplement.   */

#define CDI_DEV_KEYLADDER_BASE (0xA0U)

/* Decoders chapter devices. */
#ifndef CDI_DECODERS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_DECODERS_ID not defined.
#else
#define CDI_DECODERS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_AUDDEC_BASE     (0x00U)
#define CDI_DEV_VIDDEC_BASE     (0x20U)
#define CDI_DEV_IFMDEC_BASE     (0x40U)

/* Audio post processing chapter devices. */
#ifndef CDI_AUDPOPRO_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_AUDPOPRO_ID not defined.
#else
#define CDI_AUDPOPRO_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_AUDMIX_BASE       (0x00U)
#define CDI_DEV_AUDPOPR_BASE      (0x10U)
#define CDI_DEV_PCMPLY_BASE       (0x20U)
#define CDI_DEV_AUD_LEV_BASE      (0x30U)
#define CDI_DEV_AUD_OUT_ENC_BASE  (0x40U)
#define CDI_DEV_AUD_CAP_BASE      (0x50U)

/* Clock chapter devices. */
#ifndef CDI_CLOCK_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_CLOCK_ID not defined.
#else
#define CDI_CLOCK_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_CLKSYNC_BASE    (0x00U)
#define CDI_DEV_MASTERCLK_BASE  (0x10U)

/* Smartcard reader chapter devices. */
#ifndef CDI_SCREADER_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_SCREADER_ID not defined.
#else
#define CDI_SCREADER_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_SCREAD_BASE     (0x00U)
/* 0x20-0x3F are reserved for VG supplement.   */
/* 0x40-0x4F are reserved for customer supplement.  */
/* 0x60-0x7F are reserved for NSK supplement.  */

/* Graphics devices. */
#ifndef CDI_GRAPHICS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_GRAPHICS_ID not defined.
#else
#define CDI_GRAPHICS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_SURFACE_BASE        (0x00U)
#define CDI_DEV_BLITTER_BASE        (0x20U)
#define CDI_DEV_BLENDER_BASE        (0x40U)
#define CDI_DEV_VIEWPORT_BASE       (0x60U)
#define CDI_DEV_IMAGE_DECODER_BASE  (0x80U)

/* Analogue output stage chapter devices. */
#ifndef CDI_ANAOUTS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_ANAOUTS_ID not defined.
#else
#define CDI_ANAOUTS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_DENC_BASE       (0x00U)
#define CDI_DEV_HDDAC_BASE      (0x20U)
#define CDI_DEV_AUDOUT_BASE     (0x28U)
#define CDI_DEV_AVMIX_BASE      (0x38U)
#define CDI_DEV_SCART_BASE      (0x40U)
#define CDI_DEV_REMOD_BASE      (0x48U)
#define CDI_DEV_AVOUT_BASE      (0x50U)
#define CDI_DEV_VBI_BASE        (0x60U)

/* Memory chapter devices. */
#ifndef CDI_MEMORY_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_MEMORY_ID not defined.
#else
#define CDI_MEMORY_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_CONMEM_BASE      (0x00U)
#define CDI_DEV_GPDCHAN_BASE     (0x08U)
#define CDI_DEV_FLASH_BASE       (0x20U)
#define CDI_DEV_BSLCOMM_BASE     (0x30U)
#define CDI_DEV_CMMAPPER_BASE    (0x40U)

/* User input chapter devices. */
#ifndef CDI_USRINP_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_USRINP_ID not defined.
#else
#define CDI_USRINP_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_USRINP_BASE     (0x00U)
#define CDI_DEV_SWITCH_BASE     (0x20U)

/* User output chapter devices. */
#ifndef CDI_USROUTP_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_USROUTP_ID not defined.
#else
#define CDI_USROUTP_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_FPIND_BASE      (0x00U)
#define CDI_DEV_FPSEG_BASE      (0x20U)
#define CDI_DEV_IRBLAST_BASE    (0x40U)
#define CDI_DEV_FPTEXT_BASE     (0x60U)

/* Environment control chapter devices. */
#ifndef CDI_ENVCNTRL_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_ENVCNTRL_ID not defined.
#else
#define CDI_ENVCNTRL_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_TEMPSEN_BASE    (0x00U)
#define CDI_DEV_RELAYS_BASE     (0x10U)
#define CDI_DEV_RESET_BASE      (0x20U)
#define CDI_DEV_RTC_BASE        (0x30U)
#define CDI_DEV_POWER_BASE      (0x40U)
#define CDI_DEV_VI_BASE         (0x50U)

/* Communications chapter devices. */
#ifndef CDI_COMMS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_COMMS_ID not defined.
#else
#define CDI_COMMS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_SERIAL_BASE     (0x00U)
#define CDI_DEV_NETTUN_BASE     (0x10U)

/* Digital outputs chapter devices. */
#ifndef CDI_DIGIOUTS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_DIGIOUTS_ID not defined.
#else
#define CDI_DIGIOUTS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_DVIHDMI_BASE    (0x00U)
#define CDI_DEV_SPDIF_BASE      (0x20U)
#define CDI_DEV_1394_BASE       (0x40U)
#define CDI_DEV_DIGIOUT_BASE    (0x50U)
#define CDI_DEV_HDMI_BASE       (0x70U)

/* AV input chapter devices. */
/* No definitions. */

/* Logging and Monitoring chapter devices. */
/* No definitions. */

/* RF4CE chapter devices. */
#ifndef CDI_RF4CE_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_RF4CE_ID not defined.
#else
#define CDI_RF4CE_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_RF4CE_CTRL_BASE       (0x00U)
#define CDI_DEV_RF4CE_ZRC_INPUT_BASE  (0x20U)
#define CDI_DEV_RF4CE_HID_INPUT_BASE  (0x40U)
#define CDI_DEV_RF4CE_GENERIC_RW_BASE (0x60U)
#define CDI_DEV_RF4CE_MSO_DATA_BASE (0x80U)

/* Elementary Stream Processing devices. */
#ifndef CDI_ESPROC_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_ESPROC_ID not defined.
#else
#define CDI_ESPROC_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_ESPROC_BASE       (0x00U)

/* Watermarking devices. */
#ifndef CDI_WATERMARKING_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_WATERMARKING_ID not defined.
#else
#define CDI_WATERMARKING_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_WATERCONTROL_BASE    (0x00U)
#define CDI_DEV_WATERCHANNEL_BASE    (0x10U)

/* Software Download devices */
#ifdef CDI_BSKYB_ID
#define CDI_SWDLD_ID (CDI_BSKYB_ID)
#endif
#ifndef CDI_SWDLD_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_SWDLD_ID not defined.
#else
#define CDI_SWDLD_ID CDI_INVALID_ID
#endif
#endif

/* 0x00-0x0f are reserved for customer supplement */
#define CDI_DEV_SWDLD_BASE    (0x10U)

/* Encoders chapter devices. */
#ifndef CDI_ENCODERS_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_ENCODERS_ID not defined.
#else
#define CDI_ENCODERS_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_VIDENC_BASE     	(0x00U)
#define CDI_DEV_AUDENC_BASE     	(0x20U)
#define CDI_DEV_MUXER_BASE        	(0x40U)
#define CDI_DEV_TRANSCODEOUTPUT_BASE    (0x80U)

/* OOB chapter devices. */
#ifndef CDI_OOB_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_OOB_ID not defined.
#else
#define CDI_OOB_ID CDI_INVALID_ID
#endif
#endif

#define CDI_DEV_OOB_RX_BASE    (0x00U)
#define CDI_DEV_OOB_TX_BASE    (0x20U)


/* IOCTL definition macros. */

/* For backwards compatibility. */
#ifdef NDS_IO
#define CDI_IO NDS_IO
#endif
#ifdef NDS_IOR_I
#define CDI_IOR_I NDS_IOR_I
#endif
#ifdef NDS_IOW_I
#define CDI_IOW_I NDS_IOW_I
#endif
#ifdef NDS_IORW_I
#define CDI_IORW_I NDS_IORW_I
#endif
#ifdef NDS_IOR_T
#define CDI_IOR_T NDS_IOR_T
#endif
#ifdef NDS_IOW_T
#define CDI_IOW_T NDS_IOW_T
#endif
#ifdef NDS_IORW_T
#define CDI_IORW_T NDS_IORW_T
#endif

/* CDI_IO(device_id, ioctl_number) to be used for:
        ioctl(fd, id)
*/
#ifndef CDI_IO
#error CDI_IO not defined.
#endif

/* CDI_IOR_I(device_id, ioctl_number) to be used for:
        ioctl(fd, id, int*)
*/
#ifndef CDI_IOR_I
#error CDI_IOR_I not defined.
#endif

/* CDI_IOW_I(device_id, ioctl_number) to be used for:
        ioctl(fd, id, int)
*/
#ifndef CDI_IOW_I
#error CDI_IOW_I not defined.
#endif

/* CDI_IORW_I(device_id, ioctl_number) to be used for:
        ioctl(fd, id, int*)
*/
#ifndef CDI_IORW_I
#error CDI_IORW_I not defined.
#endif

/* CDI_IOR_T(device_id, ioctl_number, structure name) to be used for:
        ioctl(fd, id, struct*)
*/
#ifndef CDI_IOR_T
#error CDI_IOR_T not defined.
#endif

/* CDI_IOW_T(device_id, ioctl_number, structure name) to be used for:
        ioctl(fd, id, struct*)
*/
#ifndef CDI_IOW_T
#error CDI_IOW_T not defined.
#endif

/* CDI_IORW_T(device_id, ioctl_number, structure name) to be used for:
        ioctl(fd, id, struct*)
*/
#ifndef CDI_IORW_T
#error CDI_IORW_T not defined.
#endif

#endif /* __NDS_CDI_COMMONIOCTL_H__ */
/* End of File. */

