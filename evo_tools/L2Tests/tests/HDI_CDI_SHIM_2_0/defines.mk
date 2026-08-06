    add_definitions(
        # Enable real driver code paths in HDIInit / HDISetOperatingMode
        -DSYSTEM_SUPPORTED
        -DSYSTEM_ACTIVE

        # Debug level (0 = no debug output)
        -DDIAG_DEBUG_LEVEL=0
        -DDEBUG

        # Intentionally NOT defining the following flags so that the simplest
        # code paths are exercised in the L2 test build:
        #   SHIM_RUNTIME_DEBUG_SUPPORT   -> debug macros expand to empty
        #   SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT -> passive standby excluded
        #   SHIM_CONFIG_POWER_HELPER_SUPPORT    -> SHIMPower_ControlOutputs used directly
        #   SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT -> SHIMInitializeXsystemMode returns OK
        #   BOOTUP_PROFILING_ENABLED     -> profiling excluded
        #   CALL_CDI_INIT                -> CDI_Init() call excluded

        # Platform endianness
        -DIS_LITTLE_ENDIAN
        -D__LITTLE_ENDIAN
        -DCPU_LITTLE_ENDIAN

        # CDI ioctl definitions header (used by shim_debug.h ioctl macros)
        -DCDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\"

        # L2 test build marker
        -DL2_TEST_BUILD

        # Unconditional SHIM build defines (from HAL/HDI_CDI_SHIM_2_0/code/makefile)
        -DUSR_IO_CONFIG_BCA_SUPPORTED
        -DSHIM_CONFIG_DEMUX_CAPS_REFACTORING
        -DSHIM_CONFIG_MAX_RECORDINGS_SUPPORTED=2
        "-DSHIM_CONFIG_ETH_INTERFACE_NAME=\"eth0\""
        -DSHIM_CONFIG_NUM_SPDIF_DEVICES=1
        "-DSHIM_CONFIG_ALTERNATIVE_CLOCKSOURCE=\"AUDIO_DECODER\""
        -DCDI_ISSUE_10_SUPPORT
        -DADAPT_SHIM_2_HDI_4_0
        -DSHIM_RESET_CONTROL_DEVICE_SUPPORTED
        -DVERSION_INFO_SUPPORTED
        -DNEGATIVE_FILTERING_SUPPORTED
        -DHDMI_DEVICE_SUPPORTED
        -DUSR_IO_FP_KEYS_SUPPORTED
        -DUSR_IO_IR_SUPPORTED
        -DHDI_DDPLUS_PASSTHROUGH_SUPPORTED
        -DSHIM_IP_REFACTORING
        -DSHIM_CONFIG_CDI_ISSUE=15
        -DUSR_IO_FP_LED_SUPPORTED
        -DPCM_PLAYER
        -DGRAPHICS_DV3_USED
        -DSHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT
        -DSHIM_DENC_MACROVISION
        -DSPDIF_SUPPORTED
        -DHDREADY_HDMI
        -DIFRAME_SUPPORT

        # Default front-end: satellite (matches makefile default when FRONT_END is empty)
        -DSAT_FRONTEND_SUPPORTED
        -DISSUE_DISEQC_ON_SIGNAL_LOSS
        -DSHIM_CONFIG_NUM_TUNER_DEVICES=2
        -DSHIM_CONFIG_NUM_LNB_DEVICES=2

        # Build target/type strings (empty for L2 test)
        "-DHDI_CDI_SHIM_2_0_BUILD_TARGET=\"L2_TEST\""
        "-DHDI_CDI_SHIM_2_0_BUILD_TYPE=\"L2_TEST\""
        "-DHDI_CDI_SHIM_BUILD_TARGET=\"L2_TEST\""
        "-DHDI_CDI_SHIM_BUILD_TYPE=\"L2_TEST\""

        # HDMI CEC feature enables
        -DSHIM_HDMI_CEC_SUPPORT
        -DSHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY
        -DSHIM_HDMI_CEC_DISABLE_STREAM_PATH
        -DSHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE
        -DSHIM_HDMI_CEC_DIAGNOSTICS
        -DSHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
        -DSHIM_HDMI_CEC_HANDLE_REQUEST_ACTIVE_SOURCE

        # DENC output configuration mode (required by shim_denc.c)
        # Using HD YUV input with SD CVBS+S-Video output as a representative L2 test mode
        -DSHIM_CONFIG_DENC_CONFIG_MODE=1
        # These are enabled by makefile when SHIM_CONFIG_DENC_CONFIG_MODE is defined
        -DSTEREO_AUDIO_CINCH_SUPPORTED
        -DMAX_NO_VBI_DEVICES=1
        -DSHIM_VBI_SUPPORT
        -DSHIM_TELETEXT_INSERTION_ON_VBI

        # SPDIF digital attenuation control (required by shim_spdif.c)
        -DSHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL=1

        # Use fallback version strings in hdi2cdi_ver.c (avoids needing version.h)
        -DOLD_VERSION_COFIG

        # Use inline XTVSER_VERSION_STRING macro (avoids needing xtvser_common.h)
        -DMS_STUBS_INCLUDE

        # Use fake NVRAM (no real device open needed) for L2 tests
        -DHDI_FAKE_NVRAM

        # Required to enable the NVRAM_AREA_TYPE enum in apinvram.h,
        # which is used by core_4_0CommonMock.h
        -DNVRAM_MANAGER_SUPPORTED

        # Required for SD_MW_STATE_NOTIFY in apiipc.h,
        # which is used by core_4_0CommonMock.h
        -DSYSTEMD_SUPPORT
    )
