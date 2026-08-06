/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub header for L2 testing of HDI_CDI_SHIM_2_0.
 * Provides platform configuration constants required by the component source.
 * Values are taken from the BCM_MIPS_LNUX_ICS_01 reference swconfig profile.
 */

#ifndef SWCONFIG_H
#define SWCONFIG_H

/* Audio levels */
#define AUDIO_MAX_LEVEL                 0
#define AUDIO_MIN_LEVEL                 -31

/* NVRAM capacity */
#define NVRAM_SIZE                      0x2000

/* User I/O */
#define NUM_DIGITS                      4
#define USER_IO_FILE_NAME               "/NDS/config/userIO.cfg"

/* OSD */
#define MAX_OSD_LINES                   480
#define OSD_WIDTH                       720
#define MAX_OSD_COLOURS                 256

/* Speed */
#define MIN_SPEED                      -32000
#define MAX_SPEED                       32000

/* Front-end devices */
#define MAX_NO_IPFRONTEND_DEVICES       2
#define MAX_RFMOD_DEVICES               1

/* SCART indices */
#define TV_SCART                        0
#define VCR_SCART                       1

/* Graphics: viewport, blender, surface counts */
#define MAX_NUM_VIEWPORT                (6)
#define MAX_NUM_BLENDERS                (2)
#define MAX_NUM_SURFACES                (8)

/* Resolution */
#define MAX_SD_RESOLUTION_WIDTH         (720)
#define MAX_PAL_RESOLUTION_HEIGHT       (576)
#define MAX_NTSC_RESOLUTION_HEIGHT      (480)
#define MAX_HD_RESOLUTION_WIDTH         (1280)
#define MAX_HD_RESOLUTION_HEIGHT        (720)

/* VBI */
#define MAX_NO_VBI_LINES                35
#define MAX_BYTES_IN_LINE               50
#define VBI_NULL_LINE                   0
#define FIRST_TTX_ODD_LINE              7
#define LAST_TTX_ODD_LINE               22
#define FIRST_TTX_EVEN_LINE             320
#define LAST_TTX_EVEN_LINE              335
#define NO_TTX_LINES                    32

/* BCA */
#define HDI_BCA_FAKE_IDS                0
#define HDI_BCA_MANUFACTURER_ID         1
#define HDI_BCA_MODEL_ID                2
#define HDI_BCA_HARDWARE_ID             3
#define HDI_BCA_VERSION_NO              4
#define HDI_BCA_CA_IDENT_NO             5
#define HDI_BCA_RELEASE_NO              6
#define HDI_BCA_BROADCASTER             7

/* Demux / remux */
#define MAX_NUM_REMUXES                 3
#define MAX_OUTPUT_DEVICE               3
#define MAX_RASP_DEVICE                 3
#define MAX_PALYBACK                    2
#define MAX_RECORD_ITEMS                15

/* LNB defaults */
#define DEFAULT_LNB_BAND                LNB_TONE_NONE
#define DEFAULT_LNB_POLARISATION        LNB_VOLTAGE_13V

/* Decoder counts */
#define MAX_NO_AUDIO_DECODER            (1)
#define MAX_NO_IFRAME_DECODER           (1)
#define MAX_NO_PCM_PLAYER               (1)
#define MAX_NO_VIDEO_DECODER            (1)

/* AV decoder and clocksync counts (used in shim_decoder / shim_clocksync) */
#define MAX_NUM_AV_DECODERS             (1)
#define MAX_NUM_CLOCKSYNCS              (1)

/* Video surface/viewport counts for SHIM internal use */
#define SHIM_VIDEO_SURFACE_MAX          (2)
#define SHIM_VIDEO_VIEWPORT_MAX         (4)

/* DENC standard (PAL) */
#define DENC_STANDARD                   DENC_STANDARD_PAL_BDGHI
#define DENC_RESOLUTION_WIDTH           MAX_SD_RESOLUTION_WIDTH
#define DENC_RESOLUTION_HEIGHT          MAX_PAL_RESOLUTION_HEIGHT
#define DENC_TELETEXT_STANDARD          VBI_TTX_STANDARD_B
#define SHIM_DENC_SD_INPUT_INDEX        1
#define SHIM_DENC_HD_INPUT_INDEX        0

/* HDMI standard */
#define HDMI_STANDARD                   HD_STANDARD_1920x1080_I_5994
#define HDMI_RESOLUTION                 HD_STANDARD_1280x720_P_50

/* Feature enables (subset needed by unconditional code paths) */
#define AUDIO_MIXER_SUPPORTED
#define AUDIO_OUT_PUT_SUPPORTED
#define SHIM_HDMI_STANDBY_SUPPORTED
#define SHIM_ASPECT_RATIO_SUPPORT
#define SHIM_AV_OUTLET_SUPPORT
#define SHIM_AVMIXER_SUPPORT
#define SHIM_BLENDER_SUPPORT
#define SHIM_DENC_SUPPORT
#define SHIM_DIGITAL_OUTLET_SUPPORT
#define SHIM_HDMI_SUPPORT
#define HDMI_OUTLET_PRESENT
#define SHIM_SURFACE_SUPPORT
#define SHIM_VIDEOOUT_SUPPORT
#define SHIM_VIEWPORT_SUPPORT

/* Flash / NVRAM / system capabilities */
#define FLASH_SUPPORTED FLASH_SUPPORTED
#define FLASH_ACTIVE    FLASH_ACTIVE
#define NVRAM_SUPPORTED NVRAM_SUPPORTED
#define NVRAM_ACTIVE    NVRAM_ACTIVE

/*
 * Note: SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT, SHIM_CONFIG_POWER_HELPER_SUPPORT,
 *       SHIM_RUNTIME_DEBUG_SUPPORT, SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT,
 *       SHIM_CONFIG_NUM_SCART_DEVICES, SHIM_CONFIG_RFMOD_SUPPORT,
 *       SHIM_CONFIG_PANORAMA_SUPPORT, SHIM_CONFIG_RS232_SUPPORTED,
 *       SHIM_USB_HOTPLUG_SUPPORT, SHIM_ESATA_SUPPORT, PSTN_MODEM_SUPPORT,
 *       SHIM_USB_MODEM_SUPPORT, SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT,
 *       METRO_IP_TUNING, SHIM_INITIALIZE_SWM_DEVICE
 *       are intentionally NOT defined so that HDIInit/HDISetOperatingMode
 *       exercise the simplest code paths with minimal external dependencies.
 */

#endif /* SWCONFIG_H */

