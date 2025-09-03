/****************************************************************************
 *     Broadcom Corp. Confidential
 *     Copyright 1999, 2001 Broadcom Corp.  All Rights Reserved.
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bspcfg.h $
 *  $brcm_Revision: sureshkn_97358_NDS_HDI4_M3.1/12 $
 *  $brcm_Date: 3/26/13 3:50p $
 *    Description:
 *
 *  Module Description:
 *  Board-specific configuration definitions
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/board/97358/inc/bspcfg.h $
 *
 * sureshkn_97358_NDS_HDI4_M3.1/12   3/26/13 3:50p sureshkn
 * CSP633811: two stage scaling supported and divided Vram & VramEx
 * graphics memory buffer allocations.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/26   3/23/12 10:09p ksk
 * CSP513984: BSPCFG_HeapIdGfx was merged into BSPCFG_HeapIdGeneral.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/25   3/23/12 2:07a ksk
 * CSP513984: OSD default is Area.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/24   2/16/12 10:27p ksk
 * CSP503293: Addied Advanced Blit cap to bspcfg.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/23   2/13/12 6:04p ksk
 * CSP499258: Default Surface osd and Advanced blit.
 *
 * sureshkn_97358_NDS_HDI4_M3.1/9   2/6/12 5:56p sureshkn
 * CSP494266: Disable CI related code if NEXUS_HAS_DVB_CI is not defined.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/21   12/8/11 3:41p ksk
 * CSP480704: FEC_CAP need to be separated by Mod
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/20   12/7/11 10:49p ksk
 * CSP478984: VBI is newly implemented.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/19   11/24/11 2:46p ksk
 * CSP475727: Move Ebi chipselect to bspcfg
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/18   11/22/11 11:29p ksk
 * CSP475727: Moving value of DvbCiOpenSettings into bspcfg.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/17   10/21/11 9:00p ksk
 * CSP461852: Made LnbFault check optional.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/16   10/19/11 10:46p ksk
 * CSP461824: Moved NEXUS_Gpio_Open to NEXUS_Gpio_OpenAux
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/15   10/17/11 5:49p ksk
 * CSP463699: Added VramHeap.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/14   10/15/11 2:44a ksk
 * CSP463699: Check optional feature.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/13   10/12/11 1:36a ksk
 * CSP463477: Get Ber for Dvbs from SNR as default.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/12   10/10/11 8:17p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig and BSPCFG_VideoConfig
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11   10/7/11 4:09p ksk
 * CSP462445: bIsLnaExternal is changed into bIsCustomerLna.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   10/5/11 6:41p ksk
 * CSP456646: Adding option function support for frontend_sat
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   10/4/11 10:06p ksk
 * CSP456646: Add frontend capablities.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/4/11 12:42p ksk
 * CSP460584: add BSPCFG_DemuxConnectionConfig in bspcfg.h.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   9/30/11 12:06a ksk
 * CSP460584: DVB-CI board specifics
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   9/28/11 11:53p ksk
 * CSP458435: Default audio leve min is -20, max is 0.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   9/28/11 9:54p ksk
 * CSP459944: Adding params at BSPCFG_GfxConfig
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   9/27/11 5:00p ksk
 * CSP459315: Add sysConfig
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   9/23/11 3:51p ksk
 * CSP458435: Changing volume step from 26 to 25 #1. Adjust volume level
 * 0~21 #2. Add eAudioVolumeType
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/16/11 5:21p ksk
 * CSP456646: Moving board specifics from frontend_sat to bspcfg
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/15/11 9:41p ksk
 * CSP455966: Moving LNBP controller from nexus to HDI layer. #1.Removing
 * BSPCFG_COMP_NEXUS_PLATFORM_FRONT_INCLUDED #2.Adding seltop to lnbp
 * configuration
 *
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:11p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/7   12/16/10 6:49p ksk
 * CSP357327: Adding BSPCFG_SEARCHRANGE_INHZ
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/6   12/15/10 8:35p ksk
 * CSP373514: Adding HDMI
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/5   10/4/10 7:26p ksk
 * CSP356417: Adding BSPCFG_LNASHIFT_INPUT_POWER for LNA shift
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/3   6/16/10 11:27a cnovak
 * CSP325004: Change AudioLevelConfig to AudioConfig. Add elements for
 * audio feature support. Correct basename.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/2   6/16/10 10:02a cnovak
 * CSP324984: Remove bvdc.h. Replaces BFMT and BAVC references with Nexus
 * constructs where appropriate.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/15/10 4:04p cnovak
 * CSP321407: Move DAC structure from ScartConfig to DisplayConfig. Add
 * booleans to select svideo and component support to DisplayConfig. Fix
 * name of ScartConfig structure.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   5/11/10 12:05a ksk
 * CSP314912: Change BSPCFG_DISEQC_TXOUT_TONEMODE from 1 to 0
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   5/10/10 9:40p ksk
 * CSP313975: Adding Scart function feature
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/6/10 7:56p ksk
 * CSP313314: Adding SCART config
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/8   8/27/09 7:45a ksk
 * CSP253075: Always FEC_AUTO mode by BSPCFG_COMP_ALWAYS_FEC_AUTO=1
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/27   8/13/09 2:52p agadre
 * CSP246185: File cleanup.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/26   8/11/09 11:30a agadre
 * CSP246185: Enable ASTM for flexible timestamp handling.
 * Changes
 * 1) Add audio decoder handles to global bsp data.
 *
 * cnovak_NDS_HDI4_M3/36   7/30/09 5:28p cnovak
 * CSP241752: Add a flag to UsrioConfig so we know when the IR
 * configuration is being customized.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/24   7/22/09 9:19a agadre
 * CSP244894: Add the count of the data and section filters supported to
 * the board configuration. This can then be used by the demux and sectn
 * modules.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/5   6/21/09 11:46p ksk
 * CSP235370: To match up with nexux DVB-CI.
 * 1.To  Support EXT_IRQ
 * 2. To Select PPKT
 *
 * cnovak_NDS_HDI4_M3/34   6/19/09 4:55p cnovak
 * CSP238003: The beginnings of a flash configuration structure. Far from
 * complete.
 *
 * cnovak_NDS_HDI4_M3/33   6/19/09 1:21p cnovak
 * CSP238004: Modify nvram config to split NDS size from total size.
 *
 * cnovak_NDS_HDI4_M3/32   6/18/09 3:19p cnovak
 * CSP237695: Remove MPEGIIVIDEO_PREROLL. It's valid to have this feature
 * always enabled in the video driver, though we may want to configure
 * the pre-roll rate in the future.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/2   6/10/09 6:47a ksk
 * CSP235550: To add Diseqc Tx_out mode
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   6/9/09 4:44a ksk
 * CSP228332: To add MpegII preroll feature
 *
 * cnovak_NDS_HDI4_M3/29   6/4/09 5:37p cnovak
 * CSP234108: Add OSD_FORMATS to BSPCFG_GfxConfig.
 *
 * cnovak_NDS_HDI4_M3/27   5/28/09 1:57p cnovak
 * CSP232818: With the exception of the heap IDs, move heap config into
 * hdidrive.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/18   5/28/09 12:44p agadre
 * CSP228370: Change audio levels to -25 to 0 to match the customization
 * document. This change was done since we don't really support
 * amplification only attenuation from the default level.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/17   5/22/09 3:47p agadre
 * CSP232011: Add AC3, Digital audio and PCM playback as board level
 * configuration parameters.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/15   5/6/09 2:37p agadre
 * CSP228370: Change audio level to match the customization document ( 0
 * to 25)
 * Also move this audio level configuration from the audio driver to the
 * bsp directory.
 *
 * cnovak_NDS_HDI4_M3/24   4/30/09 6:00p cnovak
 * CSP227155: Remove BSPCFG_COMP_ defines. Replaced by HDI4_HAS_ defines
 * in individual components.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/14   4/22/09 3:15p agadre
 * CSP224758: Move secure heap to the end.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/13   4/22/09 2:24p agadre
 * CSP224758: Add USB heap configuration.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/12   4/16/09 2:10p agadre
 * CSP224502: Update include file to match bspcfg.c changes.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/8   3/25/09 5:05a ksk
 * CSP196178: DVB-CI board specifis
 *
 * cnovak_NDS_HDI4_M3/19   3/2/09 5:23p cnovak
 * CSP212958: Add comments to BSPCFG_GetMemoryConfig and update parameter
 * list.
 *
 * cnovak_NDS_HDI4_M3/18   2/23/09 10:31a cnovak
 * CSP196181: Fix header.
 *
 * cnovak_NDS_HDI4_M3/16   2/23/09 10:24a cnovak
 * CSP198025: Add list of supported HDI baud rates to BSPCFG_Rs232Config.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/6   2/23/09 5:40a ksk
 * CSP209638: to fix compile warning
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/5   2/19/09 9:22a ksk
 * CSP190897: For choice until S/W designed will be done for board
 * specifis
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/7   2/20/09 8:13a agadre
 * CSP180387: Remove the BSPCFG_COMP_CA_INCLUDED. CA is now controlled by
 * ICAM_SUPPORT.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/4   2/19/09 4:42a ksk
 * CSP209638: To move LNBP config from bspcfg.h to bspcfg.c
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/3   2/15/09 10:08p ksk
 * CSP209638: To add defines for LNBP
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/2   1/21/09 7:58p ksk
 * CSP204980: To chage name of HDIFRONT_NUM_TUNERS to BSPCFG_NUM_TUNERS
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   1/21/09 6:49a ksk
 * CSP204980: Add HDIFRONT_NUM_TUNERS
 *
 * cnovak_NDS_HDI4_M3/12   11/19/08 11:06a cnovak
 * CSP180387: Turn off COMP_CA until 7325B0 HSM directory is fixed.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/3   11/12/08 2:33p agadre
 * CSP180387: Inlcude CA module
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/1   9/15/08 1:13p agadre
 * CSP175308: Add tteShiftDirMsb2Lsb as a BSP parameter.
 *
 * cnovak_NDS_HDI4_M3/9   9/11/08 12:18p cnovak
 * CSP180164: Add detail to usrio structure.
 *
 * cnovak_NDS_HDI4_M3/8   9/3/08 12:32p cnovak
 * CSP179517: Add more Nexus handles to BSPCFG_Handles.
 *
 * cnovak_NDS_HDI4_M3/7   8/27/08 6:26p cnovak
 * CSP180386: Change Rs232 config. Add VideoStandards. Disable 525
 *
 * cnovak_NDS_HDI4_M3/6   8/15/08 11:06a cnovak
 * CSP174702: Add BspCfgHandles and USB config.
 *
 * cnovak_NDS_HDI4_M3/5   7/29/08 10:07a cnovak
 * CSP174702: Adding more functinoality. Turn all config calls into const
 * references so call does not need to allocate memory.
 *
 * cnovak_NDS_HDI4_M3/4   7/24/08 9:59a cnovak
 * CSP174702: Disable CA for now.
 *
 * cnovak_NDS_HDI4_M3/3   7/23/08 5:32p cnovak
 * CSP174702: Starting to replace defines with functions. More work to do.
 *
 * cnovak_NDS_HDI4_M3/2   7/21/08 12:50p cnovak
 * CSP174702: Change LNB I2C bus number.
 *
 * cnovak_NDS_HDI4_M3/1   7/14/08 3:13p cnovak
 * CSP174702: Porting to 7325.
 *
 * 97454_NDS_HDI4_Integration/ksk_NDS_HDI4_M1/1   4/3/08 6:16p ksk
 * CSP160197:
 *
 * 97454_NDS_HDI4_Integration/ksk_NDS_HDI4_MX/1   4/3/08 5:30p ksk
 * CSP160197:
 *
 * cnovak_97454_NDS_HDI4/8   3/19/08 2:12p cnovak
 * CSP158222: Add defines for configuring which FE NIMs are supportd.
 *
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/2   3/14/08 10:31a agadre
 * CSP156961: Add BSPCFG_COMP_VCR_INCLUDED = 1
 *
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1   3/5/08 2:57p agadre
 * CSP156961: Added SPCFG_COMP_RS232_INCLUDED flag
 *
 * cnovak_97454_NDS_HDI4/6   2/20/08 1:53p cnovak
 * CSP155032: Start using defines to determine which driver components are
 * to be included in the build.
 *
 * 97454_NDS_HDI4_Integration/songw_97454_NDS_HDI4/1   10/25/07 5:01p songw
 * CSP139030: Added LNB defines
 *
 * cnovak_97454_NDS_HDI4/4   10/8/07 3:12p cnovak
 * CSP115844: Change BSPCFG_N_DISPLAYS from 2 to 1.
 *
 * cnovak_97454_NDS_HDI4/3   10/2/07 10:58a cnovak
 * CSP115844: Cleaning out some old defines.
 *
 * cnovak_97454_NDS_HDI4/2   9/24/07 12:21p cnovak
 * CSP114980: Check point. Initial HDI 4 development.
 *
 * cnovak_97454_NDS_HDI4/1   9/17/07 5:50p cnovak
 * CSP114793:
 *
 ***************************************************************************/

#ifndef _BSPCFG_H_
#define    _BSPCFG_H_

#include "type.h"
#include "hditype.h"
#include "hdirs232.h"
#include "hdiosd.h"     /* OSD_FORMATS */
#include "hdifront.h"
#include "hdisys.h"
#include "hdidemux.h"


#include "nexus_display.h"
#include "nexus_video_decoder.h"
#include "nexus_still_decoder.h"
#include "nexus_graphics2d.h"
#include "nexus_ir_input.h"
#include "nexus_platform_features.h"
#include "nexus_audio_decoder.h"
#include "nexus_astm.h"
#include "nexus_gpio.h"
#include "nexus_frontend.h"
#include "nexus_frontend_satellite.h"
#include "nexus_surface_compositor_types.h"

#if NEXUS_HAS_DVB_CI
#include "nexus_dvb_ci.h"
#endif

#include "nexus_simple_video_decoder.h"
#include "nexus_simple_audio_decoder.h"

/****************************************************************************
    Miscellaneous
****************************************************************************/
#if (BCHP_CHIP == 7401)
#define BSPCFG_CPU_CLOCK            297000000
#elif (BCHP_CHIP == 7325)
#define BSPCFG_CPU_CLOCK            333000000
#elif (BCHP_CHIP == 7358)            /* TODO - FIXIT */
#define BSPCFG_CPU_CLOCK            500000000
#endif


#define BSPCFG_GPIO_NOT_USED            0xFFFFFFFF


/****************************************************************************
    Structures
****************************************************************************/
#define BSPCFG_MAX_NUMBER_DECODER   1
#define BSPCFG_NUM_AUDIO_DECODERS   1

typedef struct
{
    NEXUS_DisplayHandle              hSdDisplay;
    NEXUS_DisplayHandle              hHdDisplay;
    NEXUS_VideoWindowHandle          hSdWindow;
    NEXUS_VideoWindowHandle          hHdWindow;

    NEXUS_SurfaceClientHandle        hHdSurfaceClient;
    NEXUS_SurfaceClientHandle        hHdVideoSurfaceClient;
    NEXUS_HdmiOutputHandle            hOutputHdmi;

    NEXUS_SimpleVideoDecoderHandle    hVideoDecoder[BSPCFG_MAX_NUMBER_DECODER];
    NEXUS_StillDecoderHandle         hStillDecoder;
    NEXUS_Graphics2DHandle              hGfx2d;
    NEXUS_SimpleAudioDecoderHandle     hAudioDecoder[BSPCFG_NUM_AUDIO_DECODERS];
    NEXUS_AstmHandle                 hAstm;
} BSPCFG_Handles;

extern BSPCFG_Handles g_BspCfgHandles;

/****************************************************************************
    Driver
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_HDIGetWakeupSource_SUPPORT 0
#define BSPCFG_HDIConfigurePowerDevice_SUPPORT 0

BERR_Code
BSPCFG_GetDriverVersion(char ** pSignon, char ** pVersion);

/****************************************************************************
    Sys Configuration.
****************************************************************************/
#define BSPCFG_MAX_HDMI_DEVICE 1
#define BSPCFG_MAX_TEXTDISPLAY_DEVICE 1
#define BSPCFG_MAX_POWER_DEVICE 1
/*Optional Feature*/
#define BSPCFG_HDIWatchdogEnable_SUPPORT 0
#define BSPCFG_HDIWatchdogKick_SUPPORT 0
#define BSPCFG_HDIDiagnosticsControl_SUPPORT 0
#define BSPCFG_HDIGetNonCachedRam_SUPPORT 0
#define BSPCFG_HDIFreeNonCachedRam_SUPPORT 0
#define BSPCFG_HDIGetDeviceSoftwareAddress_SUPPORT 0
#define BSPCFG_HDIUpdateDeviceSoftware_SUPPORT 0
#define BSPCFG_HDISetRTC_SUPPORT 0
#define BSPCFG_HDIGetRTC_SUPPORT 0
#define BSPCFG_HDIGetSTBProperty_SUPPORT 0

typedef struct
{
    ULONG uVersion;

    struct
    {
        uint8_t deviceNumber;
        HDMI_INFO_V1 infoV1[BSPCFG_MAX_HDMI_DEVICE];
    }hdmi;

    struct
    {
        uint8_t deviceNumber;
        TEXT_DISPLAY_INFO_V1 infoV1[BSPCFG_MAX_TEXTDISPLAY_DEVICE];
    }textDisplay;

    struct
    {
        uint8_t deviceNumber;
        POWER_DEVICE_INFO_V1 infoV1[BSPCFG_MAX_TEXTDISPLAY_DEVICE];
    }power;

/* HDI4 spec section 7.10 - The size of non-cache memory partition should
   be pre-defined in the customization document. Our recommendation:
   - For a normal setup (USB serial, USB enet), 64K should be enough
   - For a mass storage setup, 256K is probably min, 512K is better
*/
    unsigned nonCachedRamSize;

} BSPCFG_SysConfig;

BERR_Code
BSPCFG_GetSysConfig(const BSPCFG_SysConfig ** pConfig);


/****************************************************************************
    System Memory Configuration
    pTotalMemory - size of platform memory, i.e. 64MB, 128MB, 256MB
    pDriverMemory - size of memory allocate to the PI. This memory will be
        allocated at the top of memory and will be unknown to the OS and
        application.

        Example: pTotalMemory = 128MB, pDriverMemory = 60MB
        Platform memory is 128MB and the PI (BMEM) uses memory from 68MB to
        128MB. This leaves 68MB for code/data/system (clib)

        0x00000000 - 0x04400000 code/data/OS/system
        0x04400000 - 0x08000000 PI memory
****************************************************************************/
BERR_Code
BSPCFG_GetMemoryConfig(unsigned * pDriverMemory, unsigned * pTotalMemory, unsigned * pDriverStartAddress);

/****************************************************************************
    Start replacing the defines above with function calls instead.
    Much more flexible, and allows us to change the configuration with a
    single, buildable module.

    Once a define is compiled into a customer binary, we probably won't
    be able to change it.

    If we don't need to know more than 2 or 3 values per function, use
    simple data types. If it goes beyond that, use a structure. DON'T load
    a function with 10 or 15 parameters...
****************************************************************************/

/****************************************************************************
    SDS Frontend Configuration
****************************************************************************/
/*dev0 will be (demod + tuner) for DVBS and LDPC
   dev1 will be only demod for only DVBS*/

/*Select LNB device. If there is no device at below list, just open CSP to add new one to HDI driver*/
/*7301 Ref board installs ISL9492*/
#define BSPCFG_LNBP_LNBH23    0
#define BSPCFG_LNBP_A8293    0
#define BSPCFG_LNBP_ISL6423    0
#define BSPCFG_LNBP_ISL9491    0
#define BSPCFG_LNBP_ISL9492    1

/*uFecCap Mask*/
#define BSPCFG_FEC_1_2        0x0001
#define BSPCFG_FEC_2_3        0x0002
#define BSPCFG_FEC_3_4        0x0004
#define BSPCFG_FEC_5_6        0x0008
#define BSPCFG_FEC_7_8        0x0010
#define BSPCFG_FEC_1_3        0x0020
#define BSPCFG_FEC_1_4        0x0040
#define BSPCFG_FEC_2_4        0x0080
#define BSPCFG_FEC_2_5        0x0100
#define BSPCFG_FEC_3_5        0x0200
#define BSPCFG_FEC_4_5        0x0400
#define BSPCFG_FEC_8_9        0x0800
#define BSPCFG_FEC_9_10        0x1000
#define BSPCFG_FEC_AUTO        0x2000
#define BSPCFG_FEC_NONE        0x4000

/*uModeCaps*/
#define BSPCFG_QPSK_SPECT_NON_INV        0x0001
#define BSPCFG_QPSK_SPECT_INV            0x0002
#define BSPCFG_BPSK_TYPE_1                0x0004
#define BSPCFG_BPSK_TYPE_2                0x0008
#define BSPCFG_SAT_8PSK_SPECT_NON_INV    0x0010
#define BSPCFG_SAT_8PSK_SPECT_INV        0x0020
#define BSPCFG_SAT_16APSK_SPECT_NON_INV    0x0040
#define BSPCFG_SAT_16APSK_SPECT_INV        0x0080
#define BSPCFG_SAT_32APSK_SPECT_NON_INV    0x0100
#define BSPCFG_SAT_32APSK_SPECT_INV        0x0200

/*ulPolarisationModeCap Mask*/
#define BSPCFG_VOLTAGE_MODE             0x0001
#define BSPCFG_PULSE_MODE                 0x0002
#define BSPCFG_CURRENT_MODE             0x0004
#define BSPCFG_NO_POLARISATION_CONTROL     0x8000

/*ulPolarisationCap Mask*/
#define BSPCFG_VERTICAL     0x0001
#define BSPCFG_HORIZONTAL     0x0002
#define BSPCFG_LHCP         0x0004
#define BSPCFG_RHCP         0x0008

/*Optional Feature*/
#define BSPCFG_HDISetSatFreqSearchRange_SUPPORT 0
#define BSPCFG_HDIAddSatRateParameters_SUPPORT 1
#define BSPCFG_HDISelectLnbPolarisationControlXt_SUPPORT 1
#define BSPCFG_HDIActivateLnb22KHzToneXt_SUPPORT 1
#define BSPCFG_HDISendDiseqcCommandXt_SUPPORT 1
#define BSPCFG_HDIGetSatCapabilityXt_SUPPORT 1
#define BSPCFG_HDIRequestSatLockXtEx_SUPPORT 1

/****************************************************************************
    RS232 Configuration.
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_RS232_SUPPORT 0
#define BSPCFG_HDISetRS232BaudRate_SUPPORT 1
#define BSPCFG_HDISetRS232FlowControl_SUPPORT 1
#define BSPCFG_HDIRequestRS232Tx_SUPPORT 1
#define BSPCFG_HDICancelRS232Tx_SUPPORT 1

typedef struct
{
    unsigned uartChannel;
    LOW_SPEED_BAUD_RATES eHdiBaudRate[];
} BSPCFG_Rs232Config;

BERR_Code
BSPCFG_GetRs232Config(const BSPCFG_Rs232Config ** pConfig);

/****************************************************************************
    NVRAM Configuration. We define a static data structure, so we can
    pass the pointer directly back to the caller.
****************************************************************************/
typedef struct
{
    unsigned uI2cBusNo;
    unsigned uI2cAddress;
    unsigned uNvramStart;       /* in bytes */
    unsigned uNvramTotalSize;   /* in bytes */
    unsigned uNvramNdsSize;     /* in bytes. Diff btw Total & NDS Size is for OEM use */
    unsigned uNvramPageSize;    /* in bytes */
    unsigned uWriteSettleTimeMs; /* in ms */
    unsigned uReadSettleTimeMs;  /* in ms */
} BSPCFG_NvramConfig;

BERR_Code
BSPCFG_GetNvramConfig(const BSPCFG_NvramConfig ** pConfig);

/****************************************************************************
    Display Configuration

    Might need some of this default information for each display. If so, we'll
    adjust later.
****************************************************************************/
#define BSPCFG_STILLSURFACE_SIZE 720*576*4

/*Optional Feature*/
#define BSPCFG_HDIEnableVideoPlaneXt_SUPPORT 1
#define BSPCFG_HDISetVideoPlaneFadeXt_SUPPORT 1
#define BSPCFG_HDISetVideoStandard_SUPPORT 1
#define BSPCFG_HDIEnableVideoXt_SUPPORT 1
#define BSPCFG_HDIEnableSyncs_SUPPORT 1
#define BSPCFG_HDISetAnalogueCopyProtectionXt_SUPPORT 1
#define BSPCFG_HDIPreventTapingXt_SUPPORT 1
#define BSPCFG_HDISetInputVideoWindowXt_SUPPORT 1
#define BSPCFG_HDISetOutputVideoWindowXt_SUPPORT 1
#define BSPCFG_HDIMoveOutputVideoWindowXt_SUPPORT 1
#define BSPCFG_HDIEnableIOVideoWindowsXt_SUPPORT 1
#define BSPCFG_HDIEnableLetterboxModeXt_SUPPORT 1
#define BSPCFG_HDIEnablePillarBoxModeXt_SUPPORT 1
#define BSPCFG_HDISetBackgroundXt_SUPPORT 1
#define BSPCFG_HDISetTeletextMode_SUPPORT 1
#define BSPCFG_HDIEnableVideoUserDataXt_SUPPORT 0
#define BSPCFG_HDIDisableVideoUserDataXt_SUPPORT 0
#define BSPCFG_HDISetVBIXt_SUPPORT 0
/*HD output*/
#define BSPCFG_HDOutput_SUPPORT 0
/*Still Plane*/
#define BSPCFG_StillPlane_SUPPORT 1
#define BSPCFG_HDIEnableStillPlaneXt_SUPPORT 1
#define BSPCFG_HDIResetIFrameLoadXt_SUPPORT 1
#define BSPCFG_HDIRequestIFrameLoadXt_SUPPORT 1
#define BSPCFG_HDIDecodeToStillXt_SUPPORT 1
#define BSPCFG_HDIDecodeToVideoXt_SUPPORT 0
#define BSPCFG_HDISetStillWindowXt_SUPPORT 1
#define BSPCFG_HDIEnableStillWindowXt_SUPPORT 1
#define BSPCFG_HDISetStillPlaneTilingXt_SUPPORT 1
#define BSPCFG_HDIClearStillPlaneXt_SUPPORT 1
#define BSPCFG_HDICopyIFrameBlockXt_SUPPORT 1
#define BSPCFG_HDISetStillPlaneFadeXt_SUPPORT 1

typedef struct
{
    BOOLEAN bHasHdDecoding;
    BOOLEAN bIsSimulDisplay; /*Simultaneous Display is not fully verified yet. But it might be need for 576P through HDMI or component.*/
    NEXUS_VideoFormat eDefaultSdFormat;
    NEXUS_VideoFormat eDefaultHdFormat;
    NEXUS_DisplayAspectRatio eDefaultAspectRatio;
    NEXUS_VideoFormat maxDecodeFormat;
    unsigned numDecoders;
    NEXUS_VideoFormat maxStillDecodeFormat;
    unsigned numStillDecoders;
    BOOLEAN     tteShiftDirMsb2Lsb;
    BOOLEAN  bHasSVideoOutput;      /* Platform has SVideo output */
    BOOLEAN  bHasComponentOutput;   /* Platform has Component output. It's same display to CVBS and Y/C*/
    BOOLEAN     bHasHdmiOutput;        /* Platform has HDMI output. It's different display from CVBS, YC and component*/
    struct
    {
        NEXUS_VideoDac R;       /* Component R or Pr */
        NEXUS_VideoDac G;       /* Component G or Y */
        NEXUS_VideoDac B;       /* Component B or Pb */
        NEXUS_VideoDac Y;       /* SVideo Y */
        NEXUS_VideoDac C;       /* SVideo C */
        NEXUS_VideoDac CVBS;    /* CVBS */
    }Dac;
    bool bSupport525Lines;
    bool bSupport625Lines;
    struct{
        bool bMVSupported;
        bool bTtxSupported;
        bool bWssSupported;
        bool bCgmsSupported;
        bool bApsSupported;
    }vbi;
    VIDEO_STANDARDS videoStandards[];
} BSPCFG_VideoConfig;

BERR_Code
BSPCFG_GetVideoConfig(const BSPCFG_VideoConfig ** pConfig);

/****************************************************************************
    Video Decode Configuration
****************************************************************************/
typedef struct {
    bool bMpegPrerollSupported;
} BSPCFG_DecoderConfig;

BERR_Code
BSPCFG_GetDecoderConfig(const BSPCFG_DecoderConfig ** pConfig, uint8_t uDecoderNumber);

/****************************************************************************
    DVB-CI Configuration
****************************************************************************/
/*CI slot maximum number*/
/*To support over 2 ci slot, we need an additional device for CI interface*/
#define BSPCFG_NUM_CISLOT 1

/*Optional Feature*/
#define BSPCFG_DvbCi_SUPPORT 1
#define BSPCFG_HDICiHcRelease_SUPPORT 0

typedef struct {
    unsigned ebiCS;
    bool bIsEBILittleEndian;
#if NEXUS_HAS_DVB_CI
    NEXUS_DvbCiTransportMode tsMode;
#endif
    struct {
        uint32_t readyGpio; /* GPIO for the READY/IRQ# */
        uint32_t readyExtIrq; /* EXT_IRQ for the READY/IRQ# */
        uint32_t cd1Gpio; /* GPIO for the CD1# signal */
        uint32_t cd1ExtIrq; /* EXT_IRQ for the CD1# signal */
        uint32_t cd2Gpio;/* GPIO for the CD2# signal */
        uint32_t cd2ExtIrq; /* EXT_IRQ for the CD2# signal */
        uint32_t reset;    /* GPIO for the PCMCA RESET signal */
        uint32_t vccEnable0; /* Pin 0 of vcc control circuit - pass NULL if not used */
        uint32_t vccEnable1; /* Pin 1 of vcc contrl circuit - pass NULL if not used */
        uint32_t vpp0Enable0; /* Pin 0 of vpp0 control circuit */
        uint32_t vpp0Enable1; /* Pin 1 of vpp0 contrl circuit - pass NULL if only one bit is used */
        uint32_t vpp1Enable0; /* Pin 0 of vpp1 control circuit - pass NULL if only one vpp enable is used */
        uint32_t vpp1Enable1; /* Pin 1 of vpp1 contrl circuit - pass NULL if only one bit is used */
        uint32_t ebiEnable; /* pin for EBI bus driver - pass NULL if not used */
        uint32_t vs1; /* pin for the VS1# signal - pass NULL for 5V only slots */
        uint32_t vs2; /* pin for the VS2# signal - pass NULL for 5V only slots */
    } pins;
    struct{
        uint8_t vcctristate; /* value to set vcc line to hi-z (2 bits - ignored if only one vpp pin is provided) */
        uint8_t vcc3v; /* value to set vcc line to 3.3v */
        uint8_t vcc5v; /* Value to set vcc line to 5v */
        uint8_t vpp0tristate; /* value to set vpp line to hi-z (2 bits - ignored if only one vpp pin is provided) */
        uint8_t vpp03v; /* value to set vpp line to 3.3v */
        uint8_t vpp05v; /* Value to set vpp line to 5v */
        uint8_t vpp1tristate; /* value to set vpp line to hi-z (2 bits - ignored if only one vpp pin is provided) */
        uint8_t vpp13v; /* value to set vpp line to 3.3v */
        uint8_t vpp15v; /* Value to set vpp line to 5v */
        uint8_t ebiEnable;/* Value to enable EBI bus driver for PCMCIA mode accesses */
    }values;
    /* Point of Tuner device group*/
    const DEVICE_NO *TunerDevices[BSPCFG_NUM_CISLOT];
    /*Number of tuner device group*/
    uint8_t    Tuner_num[BSPCFG_NUM_CISLOT];
} BSPCFG_CiConfig;

BERR_Code
BSPCFG_GetCiConfig(const BSPCFG_CiConfig ** pConfig);

/****************************************************************************
    USB Configuration
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_Usb_SUPPORT 0

typedef struct {
    /* External Power Polarity. True = HIGH, false = LOW */
    bool bExtPwrPolarityHigh;

} BSPCFG_UsbConfig;

BERR_Code
BSPCFG_GetUsbConfig(const BSPCFG_UsbConfig ** pConfig);

/****************************************************************************
    User IO Configuration
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_HDIActivateFrontPanelLED_SUPPORT 1
#define BSPCFG_HDIActivateAutoCommandIndicator_SUPPORT 1
#define BSPCFG_HDIActivateSevenSegmentDigit_SUPPORT 0
#define BSPCFG_HDISetLEDRingBehaviour_SUPPORT 0
#define BSPCFG_HDIGenerateTone_SUPPORT 0
#define BSPCFG_HDIActivateAutoTone_SUPPORT 0
#define BSPCFG_HDIGenerateIRTransmitterCommand_SUPPORT 0
#define BSPCFG_HDIGenerateIRMouseCommand_SUPPORT 0
#define BSPCFG_HDISetActiveIRUnit_SUPPORT 0
#define BSPCFG_HDIGetActiveIRUnit_SUPPORT 0
#define BSPCFG_HDISetKeyRepeatPeriod_SUPPORT 0
#define BSPCFG_HDIDisplayFrontPanelText_SUPPORT 0
#define BSPCFG_HDIClearFrontPanelText_SUPPORT 0
#define BSPCFG_HDIGenerateTone_SUPPORT 0

typedef struct  {
    NEXUS_IrInputMode irRemoteMode;

    /* The number of IR settings is huge, so it doesn't make sense to replicate them
       all here. If you need to customize the IR configuration, set this flag and
       modify hdiusrio.c, function BCMUSRIO_Init().
       This flag is used to indicate that custom settings have been enabled.
    */
    bool bUseCustomIrConfig;

} BSPCFG_UsrioConfig;

BERR_Code
BSPCFG_GetUsrioConfig(const BSPCFG_UsrioConfig ** pConfig);

/****************************************************************************
    Gfx (OSD) Configuration
****************************************************************************/
#define BSPCFG_FRAMEBUFFER_SIZE 720*576*4 /*size: 720*576, 4bpp, 1 Surface*/
#define BSPCFG_BACKBUFFER_SIZE 720*576*4 /*size: 720*576, 4bpp, 1 Surface*/
#define BSPCFG_PRIMARYBUFFER_SIZE 720*576*4 /*size: 720*576, 4bpp, 1 Surface*/ /* aka Front Buffer */
#define BSPCFG_SECONDARYBUFFER_SIZE 720*576*4 /*size: 720*576, 4bpp, 1 Surface*/
#define BSPCFG_SCALINGBUFFER_SIZE 90*144*4 /*size: 720/8*576/4, 4bpp, 1 Surface*/ /* used for two stage scaling */
#define BSPCFG_STILLPLANE_SIZE 720*576*4 /*size: 720*576, 4bpp, 1 Surface*/
/*Optional Feature*/
/*Area*/
#define BSPCFG_Area_SUPPORT 0
#define BSPCFG_HDISetOSDActivePage_SUPPORT 1
#define BSPCFG_HDISlideOSDArea_SUPPORT 0
#define BSPCFG_HDIFadeOSDArea_SUPPORT 0
#define BSPCFG_HDIOSDRetrieveScanlinePointer_SUPPORT 1
#define BSPCFG_HDIClearOSDAreaEx_SUPPORT 0

/*Surface*/
#define BSPCFG_Surface_SUPPORT 1
#define BSPCFG_HDIOSDSetSurfaceZOrder_SUPPORT 0
/*Advanced Blit*/
#define BSPCFG_AdvancedBlit_SUPPORT 1
/*Please enable if Qctool or Epg use pre-multiplied alpha surface*/
#define BSPCFG_EpgPreMultipliedAlpha_SUPPORT 0

typedef struct  {
    OSD_FORMATS supportedFormats;
    struct{
        bool bOsd625Line;
        COLOUR_DEPTH colorDepth;
        USHORT maxArea;
        bool bOverlapDiffFormatAreas;
        int osdAreaRam;
    }area;

    struct{
        ULONG maxNumberPrimarySurfaces;
        ULONG maxNumberBackBufferSurfaces;
        ULONG maxNumberSecondarySurfaces;
        ULONG maxNumberSurfaces;
        int maxVramExSize;
    }surface;

    struct{
        ULONG supportedOperation;
        UBYTE cacheEnabled;
        UBYTE supportedGlobalAlpha;
        HDI_BLITTER_SCALING_TYPE scalingType;
        USHORT maxUpScalerHor;
        USHORT maxUpScalerVer;
        USHORT maxDownScalerHor;
        USHORT maxOownScalerVer;
    }advancedBlit;

} BSPCFG_GfxConfig;

BERR_Code
BSPCFG_GetGfxConfig(const BSPCFG_GfxConfig ** pConfig);

/****************************************************************************
    Flash Configuration
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_Flash_SUPPORT 1

typedef struct  {
    ULONG authorizationCode;    /* Authorization code for flash update */
    void * bcaBaseAddress;      /* Build Configuration Area (BCA) base address */

} BSPCFG_FlashConfig;

BERR_Code
BSPCFG_GetFlashConfig(const BSPCFG_FlashConfig ** pConfig);


/****************************************************************************
    Heap Configuration
****************************************************************************/
typedef enum BSPCFG_HeapId {
    BSPCFG_HeapIdGeneral = 0,
    BSPCFG_HeapIdPicture = 1,
    BSPCFG_HeapIdGfx = BSPCFG_HeapIdGeneral,
    BSPCFG_HeapVram,
    BSPCFG_HeapVramEx,
    BSPCFG_HeapIdSecure,
    BSPCFG_HeapIdNonCached, /*For NDS core*/
    BSPCFG_HeapIdLast,
} BSPCFG_HeapId;

/****************************************************************************
    Audio levels Configuration
****************************************************************************/

#define MIN_AUDIO_LEVEL                   -20
#define MAX_AUDIO_LEVEL                   0
#define NUM_AUDIO_LEVELS                  (    MAX_AUDIO_LEVEL-MIN_AUDIO_LEVEL+1)

/*Optional Feature*/
#define BSPCFG_HDISetDolbyDigitalOpMode_SUPPORT 0
#define BSPCFG_HDISetAC3Downmixing_SUPPORT 0
#define BSPCFG_HDISetAC3DynamicRangeMode_SUPPORT 0
#define BSPCFG_HDIStartDigitalAudioXt_SUPPORT 0
#define BSPCFG_HDIStopDigitalAudioXt_SUPPORT 0
#define BSPCFG_HDISetAudioRouting_SUPPORT 1
#define BSPCFG_HDISetAudioLevels_SUPPORT 1
#define BSPCFG_HDISetDigitalAudioSourceXt_SUPPORT 0
#define BSPCFG_HDIPlaySoundFileXt_SUPPORT 1
#define BSPCFG_HDIStopSoundFileXt_SUPPORT 1
#define BSPCFG_HDISetDigitalAudioDelay_SUPPORT 0
#define BSPCFG_HDISetDigitalAudioMute_SUPPORT 0
#define BSPCFG_HDISetDigitalAudioLevel_SUPPORT 0

typedef struct AudioConfig
{
    bool bHasPassThru;
    struct  {
        int                     minAudioLevel;
        int                     maxAudioLevel;
        BOOLEAN                 balanceControl;
        NEXUS_AudioVolumeType     eAudioVolumeType;
        int                     AudioVolumeTblDb[NUM_AUDIO_LEVELS];
    } AudioLevels;
}AudioConfig;

BERR_Code GetAudioConfig(const AudioConfig **pAudioLevelConfig);

/****************************************************************************
    SCART support Configuration
****************************************************************************/
/*Optional Feature*/
#define BSPCFG_Scart_SUPPORT 0
#define BSPCFG_HDISetAVRoutingMode_SUPPORT 1
#define BSPCFG_HDISetRFModulatorFrequency_SUPPORT 1
#define BSPCFG_HDISetScartPin8_SUPPORT 1
#define BSPCFG_HDISetScartVideoFormat_SUPPORT 1
#define BSPCFG_HDISetIRReceiverPower_SUPPORT 0
#define BSPCFG_HDISelectAnalogueOutput_SUPPORT 0

typedef enum{
    /*Nothing supported*/
    SCARTCHIP_NONE
}ScartChipName;

typedef struct BSPCFG_ScartConfig
{
    bool bHasScartChip;
    ScartChipName scartChip;

    struct{
        bool bTvScartSupported;
        bool bVcrScartSupported;
        bool bScartLoopThruSupported;
        bool bRfSupported;
        bool bRfLoopThruSupported;
        bool bRfBothSupported;
    }AnalogOutput;

    struct{
        bool bVandRgb;
        bool bVonly;
        bool bVandYc;
        bool bVYC;
    }VcrScart;

    struct{
        bool bVandRgb;
        bool bVonly;
        bool bVandYc;
        bool bVYC;
    }TvScart;

    struct{
        uint32_t vcrArc;
        uint32_t vcrInactive;
        uint32_t vcrFB;
        uint32_t tvArc;
        uint32_t tvInactive;
        uint32_t tvFB;
        NEXUS_GpioValue arc16_9;
        NEXUS_GpioValue arc4_3;
        NEXUS_GpioValue active;
        NEXUS_GpioValue inActive;
        NEXUS_GpioValue presentRGB;
        NEXUS_GpioValue absentRGB;

    }Gpio;
} BSPCFG_ScartConfig;

BERR_Code
BSPCFG_GetScartConfig(const BSPCFG_ScartConfig **pScartConfig);

/****************************************************************************
    Feature support check
****************************************************************************/
#define BSPCFG_FEATURE_SUPPORT(x)    BSPCFG_##x##_SUPPORT
#define BSPCFG_FEATURE_CHECK(x) do {if (BSPCFG_FEATURE_SUPPORT(x)==0) {return BERR_TRACE(FEATURE_NOT_SUPPORTED);}} while(0)

#endif /* _BSPCFG_H_ */

