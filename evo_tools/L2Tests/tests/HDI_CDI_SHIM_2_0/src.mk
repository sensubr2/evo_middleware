# All HDI_CDI_SHIM_2_0 source files that are NOT guarded by a FEATURE_ check
# in HAL/HDI_CDI_SHIM_2_0/code/src.mk (i.e. unconditionally compiled files).
# Files inside ifeq($(FEATURE_xxx),...) blocks are excluded.
# External-only linker dependencies (CDI proxy) are stubbed in HDI_CDI_SHIM_2_0Test.cpp.
set( SOURCE_FILES
    # common
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/devicedebug.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdistt.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdicustomization.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/ms_stubs.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdi2cdi_ver.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdistubs.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdifront_dttv.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_fe_common.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_ip.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/hdicable.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_device_cfg.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_audio.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_rs232.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_cpu.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_dualp.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_init.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_decoder.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_power.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_dev_share.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_video.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_pnp.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_wifi.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_serial.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_usb_msd.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_partition.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/osw_fs_mount.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_buffer_manager.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_utils.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_transcoder.c

    # dvbci
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/dvbci/src/shim_xdvbci_resource.c

    # debug
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/debug/src/shim_fddbg.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/debug/src/shim_ioctl_destringify.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/debug/src/shim_debug.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/debug/src/shim_proc_hndlr.c

    # decoders
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/decoders/audio/src/shim_audiodecoder.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/decoders/audio/src/shim_audiomixer.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/decoders/audio/src/shim_pcmplayer.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/decoders/video/src/shim_videodecoder.c

    # demux
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_filter.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_main.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_tpid.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_es_filter.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_sect_filter.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_clock_filter.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_tschannel.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_rmx.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_mswrapper.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_record.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_playback.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_dmx_interface.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/demux/src/shim_eit_canning.c

    # frontend
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/satellite/src/shim_satellite_fe.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/satellite/src/shim_sat_fe_lnb.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/cable/src/shim_cable_fe.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/ip/src/shim_ip_fe.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/terrestrial/src/shim_terrestrial_fe.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/ip/src/shim_ethernet.c

    # outputs
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/audiooutputs/src/shim_audioout.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/scart/src/shim_scart.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/spdif/src/shim_spdif.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/shim_hdmi.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/avmixer/src/shim_avmixer.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/avoutlet/src/shim_avoutlet.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/denc/src/shim_denc.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/vbi/src/shim_vbi.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/digitaloutlet/src/shim_digitaloutlet.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/analog/rfmod/src/shim_rfmod.c

    # userio
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_textdisplay.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_rf4ce.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_fpindicator.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_fpkeys.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_irkeys.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_ssd.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_switch.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_usrio.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_relay.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_android_remotectrl.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/userio/src/shim_userinput.c

    # env
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/env/resetcontrol/src/shim_reset_ctrl.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/env/rtc/src/shim_rtc.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/env/temperaturesensor/src/shim_temp_sens.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/env/version/src/shim_version.c

    # memory
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/memory/flash/src/shim_flash.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/memory/flash/src/shim_flash_intf.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/memory/nvram/src/shim_nvram.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/memory/contigmem/src/shim_contig_mem.c

    # clocksync
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/clocksync/src/shim_clocksync.c

    # communications
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/communications/modem/src/shim_modem.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/communications/modem/src/shim_modem_prv.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/communications/modem/src/shim_modem_pstn.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/communications/modem/src/shim_modem_usb.c

    # graphics
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/graphics/blender/src/shim_blender.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/graphics/surface/src/shim_surface.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/graphics/viewport/src/shim_viewport.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/graphics/viewport/src/shim_aspectratio.c

    # features
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/features/panorama/src/shim_panorama.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/features/watermark/src/shim_watermark.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/features/genie/src/shim_genie.c

    # transcoders
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/transcoders/encoders/video/src/shim_videoencoder.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/transcoders/encoders/audio/src/shim_audioencoder.c
    ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/transcoders/muxer/src/shim_muxer.c
)
