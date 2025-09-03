#ULive00782570:No video observed while switching from playback to blocked radio service and then back to playback service files changed--v1.75
#ULive00889950-USB-WiFi interface support in SHIM 2.0 v2.42
#ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
#CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
#CQ=> ULive01291867 - USB related changes to report the statistics to Panorama agent CI_233
#COMPONENT_C_FILES := hdicntct.c hdihsdat.c hdiosd.c hdiqc.c hdistt.c hdiether.c contig_mem.c hdi_vidout.c
#CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254
#CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
#CQ=>ULive01493264 - Request to add the RTC Device API in the SHIM - CI_297
#CQ=>ULive01499298 - Request to add the Evolution Gaming profile Phase-2 Changes(Contig Memory Management) in MH SHIM component - CI_306
#CQ=>ULive01721808-interface for internal storage partition support
#CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
#CQ=> ULive01738313 - Watermarking feature support - CI_0427
#CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479
#CQ=>ULive02382441-SHIM Interface for file system mounting support


COMPONENT_C_FILES += common/src/devicedebug.c common/src/hdistt.c common/src/hdicustomization.c common/src/ms_stubs.c
COMPONENT_C_FILES += common/src/hdi2cdi_ver.c
COMPONENT_C_FILES += common/src/hdistubs.c
COMPONENT_C_FILES += common/src/hdifront_dttv.c
COMPONENT_C_FILES += dvbci/src/shim_xdvbci_resource.c 
COMPONENT_C_FILES += common/src/shim_fe_common.c
COMPONENT_C_FILES += common/src/shim_ip.c
COMPONENT_C_FILES += common/src/hdicable.c
COMPONENT_C_FILES += userio/src/shim_textdisplay.c
COMPONENT_C_FILES += userio/src/shim_rf4ce.c

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_C_FILES += userio/src/shim_genericrw.c
COMPONENT_C_FILES += userio/src/shim_vendor_data.c
endif

COMPONENT_C_FILES += debug/src/shim_fddbg.c
COMPONENT_C_FILES += debug/src/shim_ioctl_destringify.c
COMPONENT_C_FILES += common/src/shim_device_cfg.c

COMPONENT_C_FILES += common/src/shim_audio.c
COMPONENT_C_FILES += debug/src/shim_debug.c
COMPONENT_C_FILES += debug/src/shim_proc_hndlr.c
COMPONENT_C_FILES += decoders/audio/src/shim_audiodecoder.c
COMPONENT_C_FILES += decoders/audio/src/shim_audiomixer.c
COMPONENT_C_FILES += decoders/audio/src/shim_pcmplayer.c
ifeq ($(FEATURE_BLUETOOTH_HEADSET), used)
COMPONENT_C_FILES += decoders/audio/src/shim_audiocapture.c
COMPONENT_C_FILES += decoders/audio/src/shim_pulseaudio.c
endif

ifeq ($(FEATURE_FFV_SUPPORT), used)
COMPONENT_C_FILES += decoders/audio/src/shim_audiocapture.c
endif

COMPONENT_C_FILES += demux/src/shim_dmx_filter.c 
COMPONENT_C_FILES += demux/src/shim_dmx_main.c 
COMPONENT_C_FILES += demux/src/shim_dmx_tpid.c
COMPONENT_C_FILES += demux/src/shim_dmx_es_filter.c
COMPONENT_C_FILES += demux/src/shim_dmx_sect_filter.c
COMPONENT_C_FILES += demux/src/shim_dmx_clock_filter.c
COMPONENT_C_FILES += demux/src/shim_dmx_tschannel.c
COMPONENT_C_FILES += demux/src/shim_dmx_rmx.c
COMPONENT_C_FILES += demux/src/shim_mswrapper.c
COMPONENT_C_FILES += demux/src/shim_record.c
COMPONENT_C_FILES += demux/src/shim_playback.c
COMPONENT_C_FILES += demux/src/shim_dmx_interface.c
COMPONENT_C_FILES += demux/src/shim_eit_canning.c
COMPONENT_C_FILES += frontend/satellite/src/shim_satellite_fe.c
COMPONENT_C_FILES += frontend/satellite/src/shim_sat_fe_lnb.c
COMPONENT_C_FILES += frontend/cable/src/shim_cable_fe.c
COMPONENT_C_FILES += frontend/ip/src/shim_ip_fe.c
COMPONENT_C_FILES += frontend/terrestrial/src/shim_terrestrial_fe.c
COMPONENT_C_FILES += frontend/ip/src/shim_ethernet.c
COMPONENT_C_FILES += outputs/analog/audiooutputs/src/shim_audioout.c
COMPONENT_C_FILES += outputs/analog/scart/src/shim_scart.c
COMPONENT_C_FILES += outputs/digital/spdif/src/shim_spdif.c
COMPONENT_C_FILES += outputs/digital/hdmi/src/shim_hdmi.c
COMPONENT_C_FILES += userio/src/shim_fpindicator.c
COMPONENT_C_FILES += userio/src/shim_fpkeys.c
COMPONENT_C_FILES += userio/src/shim_irkeys.c
COMPONENT_C_FILES += userio/src/shim_ssd.c
COMPONENT_C_FILES += userio/src/shim_switch.c
COMPONENT_C_FILES += userio/src/shim_usrio.c
COMPONENT_C_FILES += userio/src/shim_relay.c
COMPONENT_C_FILES += userio/src/shim_android_remotectrl.c
COMPONENT_C_FILES += userio/src/shim_userinput.c
ifeq ($(FEATURE_BLUETOOTH_HID),used)
COMPONENT_C_FILES += userio/src/shim_hidkeys.c
endif

COMPONENT_C_FILES += env/resetcontrol/src/shim_reset_ctrl.c
COMPONENT_C_FILES += env/rtc/src/shim_rtc.c
COMPONENT_C_FILES += env/temperaturesensor/src/shim_temp_sens.c
COMPONENT_C_FILES += env/version/src/shim_version.c
COMPONENT_C_FILES += memory/flash/src/shim_flash.c
COMPONENT_C_FILES += memory/flash/src/shim_flash_intf.c
COMPONENT_C_FILES += memory/nvram/src/shim_nvram.c
COMPONENT_C_FILES += memory/contigmem/src/shim_contig_mem.c
COMPONENT_C_FILES += common/src/shim_rs232.c
COMPONENT_C_FILES += common/src/shim_cpu.c
COMPONENT_C_FILES += common/src/shim_dualp.c
COMPONENT_C_FILES += common/src/shim_init.c
COMPONENT_C_FILES += common/src/shim_decoder.c
COMPONENT_C_FILES += common/src/shim_power.c
COMPONENT_C_FILES += common/src/shim_dev_share.c
COMPONENT_C_FILES += decoders/video/src/shim_videodecoder.c
COMPONENT_C_FILES += clocksync/src/shim_clocksync.c
COMPONENT_C_FILES += communications/modem/src/shim_modem.c
COMPONENT_C_FILES += communications/modem/src/shim_modem_prv.c
COMPONENT_C_FILES += communications/modem/src/shim_modem_pstn.c
COMPONENT_C_FILES += communications/modem/src/shim_modem_usb.c
COMPONENT_C_FILES += common/src/shim_video.c
COMPONENT_C_FILES += common/src/osw_pnp.c
COMPONENT_C_FILES += common/src/osw_wifi.c
COMPONENT_C_FILES += common/src/osw_serial.c
COMPONENT_C_FILES += common/src/osw_usb_msd.c
COMPONENT_C_FILES += common/src/osw_partition.c
COMPONENT_C_FILES += common/src/osw_fs_mount.c
COMPONENT_C_FILES += graphics/blender/src/shim_blender.c
COMPONENT_C_FILES += graphics/surface/src/shim_surface.c
COMPONENT_C_FILES += graphics/viewport/src/shim_viewport.c
COMPONENT_C_FILES += graphics/viewport/src/shim_aspectratio.c
COMPONENT_C_FILES += outputs/analog/avmixer/src/shim_avmixer.c
COMPONENT_C_FILES += outputs/analog/avoutlet/src/shim_avoutlet.c
COMPONENT_C_FILES += outputs/analog/denc/src/shim_denc.c
COMPONENT_C_FILES += outputs/analog/vbi/src/shim_vbi.c
COMPONENT_C_FILES += outputs/digital/digitaloutlet/src/shim_digitaloutlet.c
COMPONENT_C_FILES += outputs/analog/rfmod/src/shim_rfmod.c
COMPONENT_C_FILES += common/src/shim_buffer_manager.c
COMPONENT_C_FILES += common/src/shim_utils.c
ifeq ($(FEATURE_BSLCOMM_DEVICE_SUPPORT),used)
COMPONENT_C_FILES += common/src/hdishim_bslcomm.c
endif
COMPONENT_C_FILES += features/panorama/src/shim_panorama.c
COMPONENT_C_FILES += features/watermark/src/shim_watermark.c
COMPONENT_C_FILES += features/genie/src/shim_genie.c

COMPONENT_C_FILES += common/src/shim_transcoder.c
COMPONENT_C_FILES+= transcoders/encoders/video/src/shim_videoencoder.c
COMPONENT_C_FILES+= transcoders/encoders/audio/src/shim_audioencoder.c
COMPONENT_C_FILES+= transcoders/muxer/src/shim_muxer.c

ifeq ($(FEATURE_RFB_VIEWER),used)
COMPONENT_C_FILES+= rfb/src/rfb_client.c
COMPONENT_C_FILES+= rfb/src/rfb_common.c
COMPONENT_C_FILES+= rfb/src/rfb_config.c
COMPONENT_C_FILES+= rfb/src/rfb_debug.c
COMPONENT_C_FILES+= rfb/src/rfb_fb.c
COMPONENT_C_FILES+= rfb/src/rfb_hextile.c
COMPONENT_C_FILES+= rfb/src/rfb_if.c
COMPONENT_C_FILES+= rfb/src/rfb_local_if.c
COMPONENT_C_FILES+= rfb/src/rfb_server.c
COMPONENT_C_FILES+= rfb/src/rfb_setup.c
COMPONENT_C_FILES+= rfb/src/rfb_task.c
COMPONENT_C_FILES+= rfb/src/rfb_keys.c
COMPONENT_C_FILES+= rfb/src/rfb_zlib.c
COMPONENT_C_FILES+= rfb/src/rfb_gfx.c
endif

### BEGIN_IRIS_CLIENT
### PURPOSE: Build IRIS Wrapper extention files
ifeq ($(IRIS_LIVE),used)
COMPONENT_C_FILES+=iris_wrapper/live/src/shim_iris_live.c
ifeq ($(IRIS_LIVE_SWESP),used)
COMPONENT_C_FILES+=iris_wrapper/live/src/shim_iris_live_esp.c
endif
ifeq ($(IRIS_LIVE_SWTSP),used)
COMPONENT_C_FILES+=iris_wrapper/live/src/shim_iris_live_tsp.c
endif
endif

ifeq ($(IRIS_DATA),used)
ifeq ($(IRIS_DATA_VIA_REMUX),used)
COMPONENT_C_FILES+=iris_wrapper/data/src/shim_iris_data_remux.c
else
ifeq ($(IRIS_DATA_VIA_LIVE_SHARING_REMUX),used)
COMPONENT_C_FILES+=iris_wrapper/data/src/shim_iris_data_remux.c
else
COMPONENT_C_FILES+=iris_wrapper/data/src/shim_iris_data_pes.c
endif
endif
endif
### END_IRIS_CLIENT

ifeq ($(FEATURE_HWESP),used)
COMPONENT_C_FILES+= esprocessor/src/shim_esprocessor.c
endif

#hdinvram.c hdiflash.c hdiflash_interface.c hdicpu.c hdisystem.c hdirs232.c hdiaudioout.c hdi_issue10_audioout.c 
