#############################################################################
#  Copyright (c) 2023  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler options
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_CC_DEFINES Exported project specific compiler defines
#
##############################################################################

################## IRIS LIVE Layer ####################
# To enable IRIS SWESP Support
IRIS_LIVE_SWESP:=unused

# To enable IRIS SWTSP Support
IRIS_LIVE_SWTSP:=unused

# To enable PMT Cache Support
IRIS_LIVE_PMT_CACHE:=unused

# PURPOSE : TO avoid multiple selectservice notification on zap
# DESCRIPTION: If enabled, this flag will
#  => avoid multiple selectservice notification when PMT cache enabled.
# WHEN TO ENABLE:
#  => If a plaform throws multiple AV component stop start during channel change when PMT caching is enabled.
#  => To reduce the system memory as DVR lite dunctionality not needed for this project
IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION:=unused

#################### IRIS DATA Layer ##################

# To enable IRIS DATA Support
IRIS_DATA:=unused

# To enable SCD Service Discovery Support
IRIS_DATA_SER_DISCOVERY :=unused

# To enable SCD via remux Support
# DESCRIPTION: If enabled, this flag will
#  => Allow the SCD data acquisition via remux.
# WHEN TO ENABLE:
#  => If platforms has performance issue(High CPU consumption) with ES filtering
#  => If SCD via ESFILTER causing driver hangup issues
IRIS_DATA_VIA_REMUX:=unused

# DESCRIPTION: If this flag is enabled, middleware will
#  => peform IRIS Data Acquisition using a dedicated SCD xconnection which shares
#     devices (DEMUX_SHARING) with other existing LIVE/REC/NULLCONS xconnections
# WHEN TO ENABLE:
#  => If project has requirement that SCD acquisition should be optimised to
#     avoid disturbance during same TS channel change
#  => If project has multi tuner support. Since SCD acquisition will only be
#     disturbed when another xconnection needs the tuner/demux, disturbance to
#     running SCD xconnection will be reduced
IRIS_DATA_FILTER_ON_SCD_XCONN:=unused

#To enable MH_NS for IRIS
IRIS_DATA_TMS_PAM:=unused

# This define is used to enable/disable IP Adaptor for RNC.
# Also to enable/disable the NS_INIT as part of IRIS.
# DESCRIPTION: If enabled, this flag will
#  => disable IP Adaptor in RNC
#  => disable NS_Init() from CORE and only does RNC_Init() to reduce
#     memory consumption
# WHEN TO ENABLE:
#  => If 'mhc_http_wrapper' not enabled in the target platform
#  => If memory constrained in the target platform and MH_NS only
#  => used for TMS via BROADCAST for IRIS PAM reception

# This replaces DAI-SDK handling under DISABLE_NS_INIT_FOR_DAI_SDK & DISABLE_NETWORK_SUPPORT for IRIS.
IRIS_DATA_TMS_PAM_DISABLE_IP:=unused


################# IRIS LIVE Fixes common to SWTSP and SWESP ##################

# DESCRIPTION: If this flag is enabled, MW will
#  => only start decoder after receiving CA authorization
# WHEN TO ENABLE:
#  => If platform shows random macroblock at the start of every channel change
#  => This fix is also required indirectly if 'DAI_CONFIG_DYNAMIC_BASELINE'
#     enabled in iris_impl.cfg as dynamic switching of clock source depends
#     on both VIDEO and AUDIO components being configured first before Start
#     invoked for any of the components.
IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => skip teletext configuration
# WHEN TO ENABLE:
#  => If platform has AV blank issues when teletext PID is configured and
#     "ENABLE_STB_TTXT_SUPPORT" not supported (like Astro DMT4 platform)
IRIS_LIVE_FIX_AVOID_TTXT_CFG:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => add a delay after NVRAM write before start LIVE AV when coming out of standby
# WHEN TO ENABLE:
#  => If NVRAM write cause heavy CPU usage spike from 'eepromwrite' driver thread
#     resulting in SWTSP/SWESP injection thread being blocked and issue cannot
#     be solved by thread priorities (Astro DMT TMM platform).
IRIS_LIVE_FIX_NVRAM_CPU_SPIKE:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => Post a VIDEO param update event with 50ms delay via video decoder thread.
# WHEN TO ENABLE:
#  => If driver throws Video Parameter Change Event with invalid video params and it has valid data after some time.
IRIS_LIVE_FIX_VIDEO_PARAMS:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => Post a clock primed event once the decoder was primed with proper clock source.
# WHEN TO ENABLE:
#  =>When  observed some issue with subtitile decoding & AV sync.if decoder start happens before clock primed.
IRIS_LIVE_CLOCK_SYNC_PRIMED_HANDLING:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => will not drop FRAME_PRESENT before PARAM_CHANGE logic if SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE was defined.
# WHEN TO ENABLE:
#  =>In DMT6 platforms, PARAMETER_CHANGE not received when going from good service to unauthorised service and back to good service.
IRIS_LIVE_FIX_FRAME_PRESENT_BEFORE_PARAMS_UPDATE:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => PSCLITE destroy and recreate xconnection which will then allow CORE to switch DEMUX for each channel change
# WHEN TO ENABLE:
#  => When switching device chain between H/W and DAI SW Live chain based on DAI service status.
#  => In PSCLITE enabled projects enabling PSCLITE_CONFIG_CREATE_XCONN_ON_CHANNEL_CHANGE feature will destroy and create xcoonection for every tune.
IRIS_LIVE_FIX_DEMUX_SWITCH_ON_ZAP:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => Avoid live sharing with existing scd for demux selection
# WHEN TO ENABLE:
#  => Demux was not allocated for the VOD playback as KAON has only one TSchannel
#  => which can be attached with chunk input and it is reserved for the SWTSP
IRIS_LIVE_FIX_AVOID_SHARING_OF_SCD_DEMUX:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => configure the pid first(startmodule)and then enable the CA system for Subtitle
# WHEN TO ENABLE:
#  => Modify the subtitle component sequenceflow Like video and audio which means configure the pid first(startmodule)and then enable the CA system.
IRIS_LIVE_FIX_DYNAMIC_SUBT_WA:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => Force the re-configure the video codec on Switching
# WHEN TO ENABLE:
#  => When video are seeing corrupted when switched from 1920 X 1020 to 704 X 576 services no av in random service.
IRIS_LIVE_FIX_FORCE_CODEC_CONFIGURUE:=unused

# DESCRIPTION: If this flag is enabled, IRIS-IMPL in MIDDLEWARE will adjust
#              the PTS returned by VIDEO_DECODER_GET_PTS ioctl as follows,
#  => only take least significant bit in PTS high field and ignore other 31 bits
#  => least significant bit in PTS high field adjusted based on STC
# WHEN TO ENABLE:
#  => If PTS high field returned by driver for VIDEO_DECODER_GET_PTS ioctl has
#     some errors but PTS low field and STC (CLOCK_SYNC_GET_VALUE) are correct
#     without any issues.
#     This has only been observed in Astro DMT4 platform till now.
IRIS_LIVE_PTS_HIGH_INVALID_HANDLING:=unused


#################### IRIS LIVE SWTSP Specific Variations ##################

# To enable SWTSP descrambler with playback chain
IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN:=unused


#################### IRIS LIVE SWTSP Specific Fixes ##################

# DESCRIPTION: If this flag is enabled, MW will
#  => force Dolby Digital Passthrough when Audio Codec is AC3
# WHEN TO ENABLE:
#  => If Dolby Digital (AC3) decoding not supported by the target platform
IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => skip configuring/setting of AC3 plus PID in driver
# WHEN TO ENABLE:
#  => If platform decoder has issues in consuming AC3 plus audio data when
#     CHUNKINPUT is attached to TSCHANNEL (SWTSP) and support for AC3 plus not
#     required (like Astro DMT4 platform)
IRIS_LIVE_SWTSP_FIX_DDP:=unused


#################### IRIS EPG Features ##################

# DESCRIPTION: If this flag is enabled, epg will
# => restrict user from changing audio,subtitles during Ad Substitution
# WHEN TO ENABLE:
# => If platform need to restricted from changing audio,subtitles during
#	 Ad Substitution
IRIS_RESTRICTIONS:=unused

# DESCRIPTION: If this flag is enabled,
# =>IRIS DIAGNOSTICS menu will be enabled
# WHEN TO ENABLE:
# => If Targeting,Download,Substitution,Reporting stats are needed
IRIS_SCREEN:=unused

# DESCRIPTION: If this flag is enabled,
# =>IRIS PROBE menu will be enabled
# WHEN TO ENABLE:
# => If IRIS Diagnostics Profile stats are needed
IRIS_SCREEN_PROBE:=unused

#################### IRIS Performance Fixes ##################

# DESCRIPTION: If this flag is enabled, MW will
#  => Free some of the section filters for EIT/SDT.
#  => Except EIT/SDT collection others will make use of less filters.
# WHEN TO ENABLE:
#  => If we need to improve boot up and channel hop performance.
IRIS_FIX_OPEN_FILTER_MONITORING:=unused

# DESCRIPTION: If this flag is enabled, MW will
#  => Increase the Kernel threads
#  => Change the policy to RR
# WHEN TO ENABLE:
#  => If we need to improve boot up performance & Hang up issue.
IRIS_FIX_KTHREAD_BOOSTER_SUPPORT:=unused

