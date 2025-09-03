/****************************************************************************
 *  Broadcom Corp. Confidential
 *  Copyright 1999, 2001 Broadcom Corp.  All Rights Reserved.
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bspcfg.c $
 *  $brcm_Revision: sureshkn_97358_NDS_HDI4_M3.1/12 $
 *  $brcm_Date: 3/26/13 3:50p $
 *  Description:
 *
 *  Module Description:
 *  Board-specific configuration definitions
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/board/97358/bsp/bspcfg.c $
 *
 * sureshkn_97358_NDS_HDI4_M3.1/12   3/26/13 3:50p sureshkn
 * CSP633811: two stage scaling supported and divided Vram & VramEx
 * graphics memory buffer allocations.
 *
 * sureshkn_97358_NDS_HDI4_M3.1/11   3/8/12 8:12p sureshkn
 * CSP494266: Enable NTSC for NSK2 tests. Some NSK test streams are in
 * NTSC format.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/26   2/16/12 10:27p ksk
 * CSP503293: Addied Advanced Blit cap to bspcfg.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/25   2/13/12 6:04p ksk
 * CSP499258: Default OSD surface.
 *
 * sureshkn_97358_NDS_HDI4_M3.1/9   2/6/12 5:56p sureshkn
 * CSP494266: Disable CI related code if NEXUS_HAS_DVB_CI is not defined.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/23   12/8/11 3:41p ksk
 * CSP480704: FEC_CAP need to be separated by Mod
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/22   12/7/11 10:59p ksk
 * CSP478984: CGMS is disabled as default.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/21   12/7/11 10:48p ksk
 * CSP478984: VBI is newly implemented.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/20   11/24/11 2:45p ksk
 * CSP475727: Move Ebi chipselect to bspcfg
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/19   11/22/11 11:20p ksk
 * CSP475727: Moving value of DvbCiOpenSettings into bspcfg.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/18   10/21/11 8:59p ksk
 * CSP461852: Made Lnb Fault check optional
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/17   10/20/11 3:07a ksk
 * CSP461852: Added LNB fault check.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/16   10/19/11 10:45p ksk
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
 * CSP462945: Redefined BSPCFG_VideoConfig and BSPCFG_DecoderConfig
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11   10/7/11 4:09p ksk
 * CSP462445: bIsLnaExternal is changed into bIsCustomerLna.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   10/5/11 6:41p ksk
 * CSP456646: Adding option function support for frontend_sat
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   10/4/11 10:06p ksk
 * CSP456646: Add Mode and Fec capability to stFrontendSatConfig
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/4/11 12:41p ksk
 * CSP460584: Adding astDemuxConnectionConfig at bspcfg.c
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   9/30/11 12:07a ksk
 * CSP460584: Enable DVB-CI
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   9/29/11 2:05p ksk
 * CSP459944: Default OSD: Surface disabled. Area enabled.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   9/28/11 9:54p ksk
 * CSP459944: BSPCFG_GfxConfig will handle more params.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   9/27/11 5:00p ksk
 * CSP459315: Add sysConfig.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   9/23/11 3:51p ksk
 * CSP458435: Changing volume step from 26 to 25 #1.Add 21 step
 * AudioVolumeTblDb #2. eAudioVolumeType is NEXUS_AudioVolumeType_eLinear
 * by default. #3. Audio balance is enabled by default.
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/16/11 5:21p ksk
 * CSP456646: Moving board specifics from frontend_sat to bspcfg
 *
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/15/11 9:41p ksk
 * CSP455966: Adding SelTop to Lnbp configuration.
 *
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:09p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/7   12/15/10 8:50p ksk
 * CSP373514: bHasHdmiOutput is disabled.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/6   12/15/10 8:35p ksk
 * CSP373514: Adding HDMI support
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/4   6/16/10 4:42p cnovak
 * CSP198038: Use STACK_START_ADDRESS, passed in by the compiler and
 * defined in hdi4_config.inc, to set the start address of the driver
 * memory (BMEM).
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/3   6/16/10 11:28a cnovak
 * CSP325004: Change AudioLevelConfig to AudioConfig. Add elements for
 * audio feature support. Correct basename.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/2   6/16/10 10:11a cnovak
 * CSP324984: Replace Magnum enums with Nexus in DisplayConfig.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/15/10 4:04p cnovak
 * CSP321407: Move DAC structure from ScartConfig to DisplayConfig. Add
 * booleans to select svideo and component support to DisplayConfig. Fix
 * name of ScartConfig structure.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/4   5/10/10 9:40p ksk
 * CSP313975: Adding Scart function feature
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   5/6/10 9:20p ksk
 * CSP313314: Default setting of ref_board scartConfig
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   5/6/10 7:56p ksk
 * CSP313314: Adding SCART config
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/28/10 8:30p ksk
 * CSP311452: stGfxConfig default changed. PALETTE | ARGB_8888
 *
 * cnovak_NDS_HDI4_M3/37   7/30/09 5:28p cnovak
 * CSP241752: Add a flag to UsrioConfig so we know when the IR
 * configuration is being customized.
 * Enable RCMM remote type.
 *
 * cnovak_NDS_HDI4_M3/36   6/26/09 11:19a cnovak
 * CSP239269: Move the version string out of bspcfg
 *
 * cnovak_NDS_HDI4_M3/35   6/22/09 11:50a cnovak
 * CSP238334: 20090622 release. Detab.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   6/21/09 11:46p ksk
 * CSP235370: To match up with nexux DVB-CI.
 * 1.To  Support EXT_IRQ
 * 2. To Select PPKT
 *
 * cnovak_NDS_HDI4_M3/33   6/19/09 4:54p cnovak
 * CSP238003: The beginnings of a flash configuration structure. Far from
 * complete.
 *
 * cnovak_NDS_HDI4_M3/32   6/19/09 1:22p cnovak
 * CSP236456: Increase VRAM size from 4MB to 6MB. Add 256 bytes to cover
 * overhead.
 *
 * cnovak_NDS_HDI4_M3/31   6/19/09 1:19p cnovak
 * CSP238004: Modify NVRAM config to split NDS size from total size.
 *
 * cnovak_NDS_HDI4_M3/30   6/17/09 2:22p cnovak
 * CSP237397: 20090618 driver release.
 *
 * cnovak_NDS_HDI4_M3/29   6/12/09 10:34a cnovak
 * CSP236169: 20090612 Driver Release.
 *
 * cnovak_NDS_HDI4_M3/28   6/4/09 6:05p cnovak
 * CSP234108: Add OSD format types to BSPCFG_GfxConfig.
 *
 * cnovak_NDS_HDI4_M3/27   6/4/09 12:35p cnovak
 * CSP234438: 20090604 driver release
 *
 * cnovak_NDS_HDI4_M3/26   5/28/09 6:10p cnovak
 * CSP233025: 20090529 driver release.
 *
 * cnovak_NDS_HDI4_M3/25   5/28/09 1:57p cnovak
 * CSP232818: Add Gfx configuration. Move heap config into hdidrive.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/19   5/22/09 3:46p agadre
 * CSP232011: Add AC3, Digital audio and PCM playback as board level
 * configuration parameters.
 *
 * cnovak_NDS_HDI4_M3/23   5/21/09 11:17a cnovak
 * CSP231790: Update release version.
 *
 * cnovak_NDS_HDI4_M3/22   5/15/09 9:24a cnovak
 * CSP230317: Change USB heap size from 512K to 256K.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/16   5/7/09 8:13a agadre
 * CSP228370: Turn off balance control to match the Customization
 * document.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/15   5/6/09 3:21p agadre
 * CSP228432: Update supported UART rates to 1200, 2400, 3600, 4800, 9600,
 * 115200 to match the customization document.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/14   5/6/09 2:34p agadre
 * CSP228370: Change audio level to match the customization document ( 0
 * to 25)
 * Also move this audio level configuration from the audio driver to the
 * bsp directory.
 *
 * cnovak_NDS_HDI4_M3/20   4/29/09 10:51a cnovak
 * CSP227098: Update version string
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/12   4/22/09 3:13p agadre
 * CSP224758: Move the secure heap at the end so the indices of the
 * general heap and USB heap are the same with or without ICAM/SVP.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/11   4/22/09 2:21p agadre
 * CSP224758: Add USB heap configuration.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/10   4/16/09 2:02p agadre
 * CSP224502: 1) Update BSPCFG_GetMemoryConfig to also return the starting
 * agddress of driver memory.
 * 2) Add heap configuration setting.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/6   3/25/09 5:05a ksk
 * CSP196178: DVB-CI board specifis
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/5   3/13/09 9:45a ksk
 * CSP217004: To fix video format again
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/4   3/13/09 4:40a ksk
 * CSP216885: To allow videostandard to be more general
 *
 * cnovak_NDS_HDI4_M3/15   3/2/09 5:30p cnovak
 * CSP212958: Update BSPCFG_GetMemoryConfig.
 *
 * cnovak_NDS_HDI4_M3/14   2/23/09 10:31a cnovak
 * CSP196181: Fix header.
 *
 * cnovak_NDS_HDI4_M3/12   2/23/09 10:24a cnovak
 * CSP198025: Add list of supported HDI baud rates to BSPCFG_Rs232Config.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/2   2/23/09 5:40a ksk
 * CSP209638: To fix compile waring.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   2/19/09 4:42a ksk
 * CSP209638: To move LNBP configure from bspcfg.h to bspcfg.c
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/4   1/23/09 10:36a agadre
 * CSP204514: Make changes to match the QCT release we are using. Modify
 * bspcfg.c so CS_PAL_BG is the only standard we support on this box.
 *
 * cnovak_NDS_HDI4_M3/9   11/14/08 4:07p cnovak
 * CSP174702: Update the driver version string.
 *
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/1   9/15/08 1:12p agadre
 * CSP175308: Add tteShiftDirMsb2Lsb as a BSP parameter.
 *
 * cnovak_NDS_HDI4_M3/7   9/11/08 12:18p cnovak
 * CSP174702: Add detail to usrio structure.
 *
 * cnovak_NDS_HDI4_M3/6   8/27/08 6:25p cnovak
 * CSP180386: Change Rs232 config. Add VideoStandards. Disable 525
 * support. Change XptConfig to DemuxConfig. Add UsrioConfig.
 *
 * cnovak_NDS_HDI4_M3/5   8/26/08 2:18p cnovak
 * CSP179961: Set default display to PAL.
 *
 * cnovak_NDS_HDI4_M3/4   8/14/08 3:43p cnovak
 * CSP174702: Add USB config and Handles.
 *
 * cnovak_NDS_HDI4_M3/3   7/29/08 10:15a cnovak
 * CSP174702: Increase driver memory to 64MB, add const data structs for
 * more config functions.
 *
 * cnovak_NDS_HDI4_M3/2   7/23/08 6:16p cnovak
 * CSP174702: Fixed GetDriverVersion.
 *
 * cnovak_NDS_HDI4_M3/1   7/23/08 2:51p cnovak
 * CSP174702: Initial Revision
 *
 ***************************************************************************/

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"
#include "bspcfg.h"

BDBG_MODULE(bspcfg);

BSPCFG_Handles g_BspCfgHandles;

/****************************************************************************
    Use functions to define the board-specific configuration parameters
    instead of defines in a header file. The problem with defines is that
    we can't change them once they're compiled into the binary. Using
    functions allows us to change the configuration of the drivers and only
    rebuild the configuration file.

    Should be easier to sync with customer changes.
****************************************************************************/

/****************************************************************************
    Driver Version
****************************************************************************/
#define BSPCFG_SIGNON_STRING    "Broadcom BCM97324/5 HDI4 Drivers"
BERR_Code
BSPCFG_GetDriverVersion(char ** pSignon, char ** pVersion)
{
    *pSignon = BSPCFG_SIGNON_STRING;
    *pVersion = NULL;

    return BERR_SUCCESS;
}

/****************************************************************************
    Sys Configuration.
****************************************************************************/
const BSPCFG_SysConfig stSysConfig =
{
    1, /*Version*/
    /*hdmi*/
    {
        0,
        {
            {
                0,     /*hdmi_version_major*/ /* Major version in number */
                0,    /*hdmi_version_minor*/ /* Minor version in number */
                0,    /*hdmi_version_revision*/ /* Revision in alphabet a,b,c,.. */
                0,    /*reserved1*/
                0,    /*hdcp_version_major*/ /* Major version in number */
                0,    /*hdcp_version_minor*/ /* Minor version in number */
                0,    /*hdcp_version_revision*/ /* Revision in alphabet a,b,c,.. */
                0,    /*reserved2*/
            }
        }
    },
    /*textDisplay*/
    {
        0,
        /*Customer should set blow info*/
        {
            {
                  0,    /*supported_charset*//* Bit fields of the supported charset */
                  0,    /*number_of_rows*//* Number of rows in the device */
                  0,    /*number_of_units_in_row*//* Number of text units which can be displayed in a row */
                 0    /*reserved*/
            }
        }
    },
    /*Power*/
    {
        1,
        {
            {
                0,    /*SHUTDOWN_MODE_SUPPORTED, PASSIVE_STANDBY_MODE_SUPPORTED*/
                  0,    /*WAKE_UP_SOURCE_POWER_ON, WAKE_UP_SOURCE_IR, WAKE_UP_SOURCE_FP, WAKE_UP_SOURCE_ALARM*/
                  0    /*max_alarm_duration*/
            }
        }
    },

    /* HDI4 spec section 7.10 - The size of non-cache memory partition should
    be pre-defined in the customization document. Our recommendation:
    - For a normal setup (USB serial, USB enet), 64K should be enough
    - For a mass storage setup, 256K is probably min, 512K is better
    */
    (256 * 1024) /*nonCachedRamSize*/
};
BERR_Code
BSPCFG_GetSysConfig(const BSPCFG_SysConfig ** pConfig)
{
    *pConfig = &stSysConfig;

    return BERR_SUCCESS;
}


/****************************************************************************
****************************************************************************/
#ifndef NEXUS_BCM_HDI_TWEAK
#ifndef STACK_START_ADDRESS
#error "You must define STACK_START_ADDRESS"
#endif
#endif //!NEXUS_BCM_HDI_TWEAK

BERR_Code
BSPCFG_GetMemoryConfig(unsigned * pDriverMemory, unsigned * pTotalMemory, unsigned * pDriverStartAddress)
{
    //BDBG_ASSERT(pDriverMemory);
    //BDBG_ASSERT(pTotalMemory);

    *pTotalMemory = (128 * 1024 * 1024);

#ifndef NEXUS_BCM_HDI_TWEAK
    /* Driver memory start address begins at the stack pointer */
    *pDriverStartAddress = (STACK_START_ADDRESS & 0x0FFFFFFF);
#endif //!NEXUS_BCM_HDI_TWEAK

    /* Size of device memory allocated to the Broadcom drivers. */
    *pDriverMemory = *pTotalMemory - *pDriverStartAddress;

    return BERR_SUCCESS;
}

/****************************************************************************
    NVRAM Configuration
****************************************************************************/
const BSPCFG_NvramConfig stNvramConfig = {
    0,      /* I2C Bus Number */
    0x50,   /* I2C Addr */
    0,      /* NVRAM Start */
    0x8000, /* NVRAM Total Size */
    0x7c00, /* NVRAM NDS Size. Diff btw Total & NDS size is for OEM use */
    64,     /* NVRAM Page Size */
    5,      /* Write Settle Time */
    5,      /* Read Settle Time */
};

BERR_Code
BSPCFG_GetNvramConfig(const BSPCFG_NvramConfig ** pConfig)
{
    *pConfig = &stNvramConfig;

    return BERR_SUCCESS;
}

/****************************************************************************
    RS232 UART Configuration
****************************************************************************/
const BSPCFG_Rs232Config stRs232Config = {
    1,  /* uart channel */
    {   /* supported HDI baud rates */
        //BAUD_110,
        //BAUD_300,
        //BAUD_600,
        BAUD_1200,
        //BAUD_1800,
        BAUD_2400,
        BAUD_3600,
        BAUD_4800,
        //BAUD_7200,
        BAUD_9600,
        //BAUD_14400,
        //BAUD_19200,
        //BAUD_28800,
        //BAUD_38400,
        //BAUD_57600,
        //BAUD_76800,
        BAUD_115200,
        -1, /* MUST BE HERE to end the list */
    },
};

BERR_Code
BSPCFG_GetRs232Config(const BSPCFG_Rs232Config ** pConfig)
{
    *pConfig = &stRs232Config;

    return BERR_SUCCESS;
}

/****************************************************************************
    Frontend Configuration
****************************************************************************/


/****************************************************************************
****************************************************************************/
const BSPCFG_VideoConfig stDisplayConfig = {
    FALSE, /*bHasHdDecoding*/
    FALSE, /*bIsSimulDisplay*/
    NEXUS_VideoFormat_ePal,    /* eDefaultSdFormat */
    NEXUS_VideoFormat_e576p, /* eDefaultHdFormat */
    NEXUS_DisplayAspectRatio_e4x3, /* eDefaultAspectRatio */
    NEXUS_VideoFormat_ePal,/*maxDecodeFormat*/
    1, /*numDecoders*/
    NEXUS_VideoFormat_ePal,/*maxStillDecodeFormat*/
    1, /*numStillDecoders*/
    TRUE, /*tteShiftDirMsb2Lsb*/
    FALSE, /* bHasSVideoOutput */
    FALSE, /* bHasComponentOutput */
    FALSE, /* bHasHdmiOutput*/
    /* DAC assignments. CVBS is always used.
    SVideo and Component assignements are only used if bHasSVideoOutput or
    bHasComponentOutput is TRUE, or if SCART is enabled (see SCART structure
    below).
    Use NEXUS_VideoDac_eNone when a DAC is not attached.
    */
    {
        NEXUS_VideoDac_e3,          /* Component R or Pr */
        NEXUS_VideoDac_e2,          /* Component G or Y */
        NEXUS_VideoDac_e1,          /* Component B or Pb */
        NEXUS_VideoDac_eNone,       /* SVideo Y */
        NEXUS_VideoDac_eNone,       /* SVideo C */
        NEXUS_VideoDac_e0,          /* CVBS */
    },
#ifdef QC_harm_api
    TRUE, /* Enabled NTSC for NSK2 CA Tests. */ /*bSupport525Lines*/
#else
    FALSE, /*bSupport525Lines*/
#endif
    TRUE, /*bSupport625Lines*/
    /*vbi*/
    {
        (bool)BSPCFG_FEATURE_SUPPORT(HDISetAnalogueCopyProtectionXt), /*bMVSupported*/
        (bool)BSPCFG_FEATURE_SUPPORT(HDISetTeletextMode),/*bTtxSupported*/
        false,/*bWssSupported*/
        false,/*bCgmsSupported*/
        false,/*bApsSupported*/
    },

    {   /* Supported videoStandards */
        CS_PAL_BG,
        /*only to support fixed videostandard*/
#if 0
        CS_PAL_I,
        CS_PAL_N,
        CS_SECAM,
        //CS_NTSC_625,
        //CS_NTSC_M,
        //CS_PAL_M,
        //CS_SECAM_M,
        //CS_PAL_525,
        CS_PAL_DK,
        CS_PAL_H,
#endif
        -1, /* MUST BE HERE to end the list */
    }
};

BERR_Code BSPCFG_GetVideoConfig(const BSPCFG_VideoConfig ** pConfig)
{
    *pConfig = &stDisplayConfig;
    return BERR_SUCCESS;
}

/****************************************************************************
****************************************************************************/
const BSPCFG_DecoderConfig stDecoderConfig = {
    FALSE /*bMpegPrerollSupported*/
};

BERR_Code
BSPCFG_GetDecoderConfig(const BSPCFG_DecoderConfig ** pConfig, uint8_t uDecoderNumber)
{
    *pConfig = &stDecoderConfig;
    return BERR_SUCCESS;
}

/****************************************************************************
****************************************************************************/
BERR_Code
BSPCFG_GetFeatures()
{

    return BERR_SUCCESS;
}

/****************************************************************************
    DVB-CI Configuration
****************************************************************************/
/* Slot0's tuner devices*/
const DEVICE_NO slot0tunerdevices[] = {0};

#define NEXUS_DVB_CI_CHIP_SELECT     3
#define NEXUS_DVB_CI_MEMORY_BASE     (0x12000000)
#define NEXUS_DVB_CI_MEMORY_LENGTH (1024*1024)

const BSPCFG_CiConfig stCiConfig = {
    NEXUS_DVB_CI_CHIP_SELECT,/*ebiCS*/
    FALSE, /*bIsEBILittleEndian*/
#if NEXUS_HAS_DVB_CI
    NEXUS_DvbCiTransportMode_ePpkt, /*tsMode*/
#endif
    /*Pins*/
    {
        (NEXUS_GpioType_eStandard<<16)|96, /*readyGpio*/
        BSPCFG_GPIO_NOT_USED, /*readyExtIrq*/
        (NEXUS_GpioType_eStandard<<16)|100, /*cd1Gpio*/
        BSPCFG_GPIO_NOT_USED, /*cd1ExtIrq*/
        BSPCFG_GPIO_NOT_USED, /*cd2Gpio*/
        BSPCFG_GPIO_NOT_USED, /*cd2ExtIrq*/
        (NEXUS_GpioType_eStandard<<16)|78, /*reset*/
        (NEXUS_GpioType_eStandard<<16)|76, /*vccEnable0*/
        (NEXUS_GpioType_eStandard<<16)|77, /*vccEnable1*/
        (NEXUS_GpioType_eStandard<<16)|74, /*vpp0Enable0*/
        (NEXUS_GpioType_eStandard<<16)|75, /*vpp0Enable1*/
        BSPCFG_GPIO_NOT_USED, /*vpp1Enable0*/
        BSPCFG_GPIO_NOT_USED, /*vpp1Enable1*/
        BSPCFG_GPIO_NOT_USED, /*ebiEnable*/
        BSPCFG_GPIO_NOT_USED, /*vs1*/
        BSPCFG_GPIO_NOT_USED  /*vs2*/
    },
    /*values*/
    {
        0, /*vcctristate; */
        2, /*vcc3v */
        1, /*vcc5v*/
        0, /*vpp0tristate; */
        2, /*vpp03v */
        1, /*vpp05v*/
        0, /*vpp1tristate; */
        2, /*vpp13v*/
        1, /*vpp15v*/
        0 /*ebiEnable*/
    },
    {
        slot0tunerdevices   /*pointer of slot0 tuner group*/
    },
    {
        1                   /* number of slot0 tuner group*/
    }
};




BERR_Code
BSPCFG_GetCiConfig(const BSPCFG_CiConfig ** pConfig)
{
    *pConfig = &stCiConfig;
    return BERR_SUCCESS;
}

/****************************************************************************
    USB Configuration
****************************************************************************/
const BSPCFG_UsbConfig stUsbConfig = {
    /* External Power Polarity. True = HIGH, false = LOW */
    false
};

BERR_Code
BSPCFG_GetUsbConfig(const BSPCFG_UsbConfig ** pConfig)
{
    *pConfig = &stUsbConfig;
    return BERR_SUCCESS;
}

/****************************************************************************
    User IO Configuration
****************************************************************************/
const BSPCFG_UsrioConfig stUsrConfig = {
    NEXUS_IrInputMode_eRemoteA,
    //NEXUS_IrInputMode_eCirRcmmRcu,
    /* The number of IR settings is huge, so it doesn't make sense to replicate them
       all here. If you need to customize the IR configuration, set this flag and
       modify hdiusrio.c, function BCMUSRIO_Init().
       This flag is used to indicate that custom settings have been enabled.
    */
    false,
};

BERR_Code
BSPCFG_GetUsrioConfig(const BSPCFG_UsrioConfig ** pConfig)
{
    *pConfig = &stUsrConfig;

    return BERR_SUCCESS;
}

/****************************************************************************
    Gfx (OSD) Configuration
****************************************************************************/
const BSPCFG_GfxConfig stGfxConfig = {
    (PALETTE|ARGB_8888), /*supportedFormats*/
    {
        TRUE, /*bOsd625Line*/
        TWO_FIVE_SIX_COLOURS, /*colorDepth*/
        0, /*maxArea*/
        FALSE, /*bOverlapDiffFormatAreas*/
        (720*576*4) /*osdAreaRam*/
    },
    {
        1, /*maxNumberPrimarySurfaces*/
        1, /*maxNumberBackBufferSurfaces*/
        0, /*maxNumberSecondarySurfaces*/
        (1+1+0), /*maxNumberSurfaces*/
        (10 * 1024 * 1024), /* maxVramExSize */
    },
    {
        (HDI_BLIT_MODE_FILL | HDI_BLIT_MODE_COPY ), /*supportedOperation*//*| HDI_BLIT_MODE_BLEND_SRC_OVER */
        1, /*cacheEnabled*/
        0, /*supportedGlobalAlpha*/
        HDI_BLITTER_CONTINUOUS_SCALING,/*scalingType*/
        32, /*maxUpScalerHor*/
        32, /*maxUpScalerVer*/
        32, /*maxDownScalerHor*/
        32, /*maxOownScalerVer*/
    },
};

BERR_Code
BSPCFG_GetGfxConfig(const BSPCFG_GfxConfig ** pConfig)
{
    *pConfig = &stGfxConfig;

    return BERR_SUCCESS;
}

/****************************************************************************
    Flash Configuration
****************************************************************************/
const BSPCFG_FlashConfig stFlashConfig = {
    0x4252434D,         /* Authorization code for flash update */
    (void *)0xBFC04000, /* Build Configuration Area (BCA) base address */
};

BERR_Code
BSPCFG_GetFlashConfig(const BSPCFG_FlashConfig ** pConfig)
{
    *pConfig = &stFlashConfig;

    return BERR_SUCCESS;
}


/****************************************************************************
    SCART support Configuration by Customization document
****************************************************************************/
const BSPCFG_ScartConfig scartConfig = {
    false,
    SCARTCHIP_NONE,
    /*AnalogOutput*/
    {
        false, /*bTvScartSupported*/
        false, /*bVcrScartSupported*/
        false, /*bScartLoopThruSupported*/
        false, /*bRfSupported*/
        false, /*bRfLoopThruSupported*/
        false /*bRfBothSupported*/
    },
    /*VcrScart*/
    {
        false, /*bVandRgb*/
        false, /*bVonly*/
        false, /*bVandYc*/
        false /*bVYC*/
    },
    {
        true, /*bVandRgb*/
        true, /*bVonly*/
        false, /*bVandYc*/
        false /*bVYC*/
    },
    {
        BSPCFG_GPIO_NOT_USED, /*vcrArc*/
        BSPCFG_GPIO_NOT_USED, /*vcrInactive*/
        BSPCFG_GPIO_NOT_USED, /*vcrFB*/
        BSPCFG_GPIO_NOT_USED, /*tvArc*/
        BSPCFG_GPIO_NOT_USED, /*tvInactive*/
        BSPCFG_GPIO_NOT_USED, /*tvFB*/
        NEXUS_GpioValue_eHigh, /*arc16_9*/
        NEXUS_GpioValue_eLow, /*arc4_3*/
        NEXUS_GpioValue_eLow, /*active*/
        NEXUS_GpioValue_eHigh, /*inActive*/
        NEXUS_GpioValue_eHigh, /*presentRGB*/
        NEXUS_GpioValue_eLow /*absentRGB*/
    }
};

BERR_Code
BSPCFG_GetScartConfig(const BSPCFG_ScartConfig **pScartConfig)
{
    *pScartConfig = &scartConfig;
    return BERR_SUCCESS;
}

