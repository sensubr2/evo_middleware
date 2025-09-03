element * CHECKEDOUT

#element * .../7358_HDI_PORT/LATEST
#mkbranch 7358_HDI_PORT

#file update
#nexus
element /nexus/platforms/97358/src/ucos/nexus_platform_os.c /main/3
element /nexus/modules/frontend/7346/include/nexus_frontend_7346.h /main/9
element /nexus/modules/frontend/7346/src/nexus_frontend_7346.c /main/10

#Branch check-in
element /magnum/commonutils/sur/7038/bsur_private.h /main/Hydra_Software_Devel/SW7358-245/1
element /magnum/basemodules/chp/7358/bchp_pwr_impl.c /main/Hydra_Software_Devel/SW7358-246/1

#Branch check-in at 7358_HDI_PORT
#BSEAV
element /BSEAV/lib/bfile/bfile_types.h /main/7358_HDI_PORT/1
#nexus
element /nexus/modules/core/7400/include/nexus_watchdog.h /main/7358_HDI_PORT/1
element /nexus/platforms/97358/build/platform_modules.inc /main/7358_HDI_PORT/1
element /nexus/platforms/97400/build/platform_app.inc /main/7358_HDI_PORT/1
element /nexus/platforms/97358/src/nexus_platform_pinmux.c /main/7358_HDI_PORT/1

#HDI4_M31_97301_201XXXXX: Release Lable
#HDI4_M31_97301: Floating Lable

#97358 phase4.0 Take2

element * REFSW_RELEASE_97358_20120313

# Basemodules
load /magnum/basemodules/std
load /magnum/basemodules/dbg/ucos
load /magnum/basemodules/dbg/bdbg.c
load /magnum/basemodules/dbg/bdbg.h
load /magnum/basemodules/dbg/bdbg.inc
load /magnum/basemodules/dbg/bdbg_log.h
load /magnum/basemodules/dbg/bdbg_app.h
load /magnum/basemodules/dbg/bdbg_fifo.c
load /magnum/basemodules/dbg/bdbg_fifo.h
load /magnum/basemodules/dbg/bdbg_os_priv.h
load /magnum/basemodules/dbg/bdbg_output.c
load /magnum/basemodules/dbg/bdbg_priv.h
load /magnum/basemodules/err
load /magnum/basemodules/kni/bkni.inc
load /magnum/basemodules/kni/ucos
load /magnum/basemodules/reg
load /magnum/basemodules/chp/bchp.h
load /magnum/basemodules/chp/bchp.c
load /magnum/basemodules/chp/bchp_priv.h
load /magnum/basemodules/chp/bchp_pwr.c
load /magnum/basemodules/chp/bchp_pwr.h
load /magnum/basemodules/chp/7358/bchp_7358.c
load /magnum/basemodules/chp/7358/bchp_7358.h
load /magnum/basemodules/chp/7358/bchp_avs.c
load /magnum/basemodules/chp/7358/bchp_avs.h
load /magnum/basemodules/chp/7358/bchp_pwr_resources.c
load /magnum/basemodules/chp/7358/bchp_pwr_resources.h
load /magnum/basemodules/chp/7358/bchp_pwr_impl.c
load /magnum/basemodules/chp/7358/bchp_pwr_resources_priv.h
load /magnum/basemodules/chp/7358/rdb
load /magnum/basemodules/chp/bchp.inc
load /magnum/basemodules/chp/3410
load /magnum/basemodules/chp/3412/rdb/a0/bchp_bcm3412_regs.h
load /magnum/basemodules/int/bint.c
load /magnum/basemodules/int/bint.h
load /magnum/basemodules/int/bint_dump.h
load /magnum/basemodules/int/bint_dump.c
load /magnum/basemodules/int/bint_plat.h
load /magnum/basemodules/int/bint_stats.h
load /magnum/basemodules/int/7358
load /magnum/basemodules/int/bint.inc
load /magnum/basemodules/mem  
load /magnum/basemodules/tmr/7358
load /magnum/basemodules/tmr/btmr.inc
#NA-HDI load /magnum/basemodules/test
load /magnum/basemodules/dsp/bdsp.inc
load /magnum/basemodules/dsp/common
load /magnum/basemodules/dsp/7358

# Commonutils
load /magnum/commonutils/acm
load /magnum/commonutils/avc/7358
load /magnum/commonutils/avc/bavc.inc
load /magnum/commonutils/csc
load /magnum/commonutils/fmt
load /magnum/commonutils/img
load /magnum/commonutils/lst
load /magnum/commonutils/mrc/7358
load /magnum/commonutils/mrc/bmrc.inc
load /magnum/commonutils/mth
load /magnum/commonutils/pxl
load /magnum/commonutils/rdc/7358
load /magnum/commonutils/rdc/brdc.inc
load /magnum/commonutils/rsp
load /magnum/commonutils/sur/7358
load /magnum/commonutils/sur/bsur.inc
load /magnum/commonutils/vdb
load /magnum/commonutils/xdm
load /magnum/commonutils/udp
load /magnum/commonutils/afl
load /magnum/commonutils/vlc

# Portinginterface
load /magnum/portinginterface/gio/7358
load /magnum/portinginterface/gio/bgio.inc
load /magnum/portinginterface/i2c/7358
load /magnum/portinginterface/i2c/bi2c.inc
load /magnum/portinginterface/pwr/7358
load /magnum/portinginterface/pwr/bpwr.inc
load /magnum/portinginterface/xpt/7358
load /magnum/portinginterface/xpt/base2
load /magnum/portinginterface/xpt/bxpt.inc
load /magnum/portinginterface/xvd/7358
load /magnum/portinginterface/xvd/bxvd.inc
load /magnum/portinginterface/vdc/7358
load /magnum/portinginterface/vdc/bvdc.inc
load /magnum/portinginterface/vbi/7358
load /magnum/portinginterface/vbi/bvbi.inc
load /magnum/portinginterface/hdm/7358
load /magnum/portinginterface/hdm/bhdm.inc
load /magnum/portinginterface/ast/bast.h
load /magnum/portinginterface/ast/bast.c
load /magnum/portinginterface/ast/bast_priv.h
load /magnum/portinginterface/ast/g3
load /magnum/portinginterface/ast/g3/7358
load /magnum/portinginterface/ast/bast.inc
load /magnum/portinginterface/grc/7358
load /magnum/portinginterface/grc/bgrc.inc
load /magnum/portinginterface/dma/7358
load /magnum/portinginterface/dma/bdma.inc
load /magnum/portinginterface/icp/7358
load /magnum/portinginterface/icp/bicp.inc
load /magnum/portinginterface/irb/7358
load /magnum/portinginterface/irb/birb.inc
load /magnum/portinginterface/kir/7358
load /magnum/portinginterface/kir/bkir.inc
load /magnum/portinginterface/kpd/7358
load /magnum/portinginterface/kpd/bkpd.inc
load /magnum/portinginterface/led/7358
load /magnum/portinginterface/led/bled.inc
load /magnum/portinginterface/pwm/7358
load /magnum/portinginterface/pwm/bpwm.inc
load /magnum/portinginterface/urt/7358
load /magnum/portinginterface/urt/burt.inc
load /magnum/portinginterface/spi/7358
load /magnum/portinginterface/spi/bspi.inc
load /magnum/portinginterface/ape/7358
load /magnum/portinginterface/ape/bape.inc
load /magnum/portinginterface/mmd/7358
load /magnum/portinginterface/mmd/bmmd.inc
load /magnum/portinginterface/scd/7358
load /magnum/portinginterface/scd/bscd.inc
load /magnum/portinginterface/hsm/7358
load /magnum/portinginterface/hsm/bhsm.inc

# magnum syslibs
load /magnum/syslib/astmlib/7358
load /magnum/syslib/astmlib/bastmlib.inc
load /magnum/syslib/framework/7358
load /magnum/syslib/framework/bsyslib_framework.inc
load /magnum/syslib/grclib/7358
load /magnum/syslib/grclib/bgrclib.inc
load /magnum/syslib/msglib/7358
load /magnum/syslib/msglib/bmsglib.inc
load /magnum/syslib/pcrlib/7358
load /magnum/syslib/pcrlib/bpcrlib.inc
load /magnum/syslib/pvrlib
load /magnum/syslib/synclib/7358
load /magnum/syslib/synclib/bsynclib.inc
load /magnum/syslib/vbilib
load /magnum/syslib/hdcplib/7358
load /magnum/syslib/hdcplib/bhdcplib.inc
load /magnum/syslib/hdmlib
load /magnum/syslib/hdmlib/bhdmlib.inc

# Appframework
#NA-HDI load /rockford/appframework/src/linuxuser
#NA-HDI load /rockford/appframework/src/linuxclient
#NA-HDI load /rockford/appframework/src/linuxemu/client
#NA-HDI load /rockford/appframework/src/common
#NA-HDI load /rockford/appframework/src/board/97358
#NA-HDI load /rockford/appframework/build
#NA-HDI load /rockford/appframework/samples

# Unit test
#NA-HDI load /rockford/unittests/portinginterface/vdc
#NA-HDI load /rockford/applications/xvd_static_test
#NA-HDI load /rockford/applications/simple_vdc
#NA-HDI load /rockford/applications/ast_static_test
#NA-HDI load /rockford/applications/bmetest 
#NA-HDI load /rockford/applications/menulib 
#NA-HDI load /rockford/applications/av_test
#NA-HDI load /rockford/unittests/basemodules/dsp/raaga
#NA-HDI load /rockford/unittests/portinginterface/ape/97358

# Nexus
load /nexus/base/base.inc
load /nexus/base/include/ucos
load /nexus/base/include/b_objdb.h
load /nexus/base/include/nexus_base.h
load /nexus/base/include/nexus_base_driver.h
load /nexus/base/include/nexus_base_mmap.h
load /nexus/base/include/nexus_base_os.h
load /nexus/base/include/nexus_base_types.h
load /nexus/base/src/ucos
load /nexus/base/src/b_objdb.c
load /nexus/base/src/nexus_base.c
load /nexus/base/src/nexus_base_mmap.c
load /nexus/base/src/nexus_base_os_priv.h
load /nexus/base/src/nexus_base_priv.h
load /nexus/base/src/nexus_base_scheduler.c
load /nexus/build/os/ucos
load /nexus/build/tools
load /nexus/build/generate_nexus_config.pl
load /nexus/build/Makefile
load /nexus/build/module_vars.pl
load /nexus/build/nexus.inc
load /nexus/build/nexus_defs.inc
load /nexus/docs
load /nexus/examples
load /nexus/lib/build
#NA-HDI load /nexus/lib/dtcp_ip
load /nexus/lib/os

load /nexus/modules/astm/7358
load /nexus/modules/audio/7358
load /nexus/modules/core/7358
load /nexus/modules/display/7358
load /nexus/modules/dma/7358
#NA-HDI load /nexus/modules/file
load /nexus/modules/frontend/common
#NA-HDI load /nexus/modules/frontend/3440
load /nexus/modules/frontend/7358
load /nexus/modules/frontend/frontend.inc
load /nexus/modules/gpio/7358
load /nexus/modules/graphics2d/7358
load /nexus/modules/hdmi_output/7358
load /nexus/modules/i2c/7358
load /nexus/modules/input_capture/7358
load /nexus/modules/ir_blaster/7358
load /nexus/modules/ir_input/7358
load /nexus/modules/keypad/7358
load /nexus/modules/led/7358
#NA-HDI load /nexus/modules/playback
load /nexus/modules/pwm/7358
#NA-HDI load /nexus/modules/record
load /nexus/modules/security/7358
#NA-HDI load /nexus/modules/simple_decoder
load /nexus/modules/smartcard/7358
load /nexus/modules/spi/7358
load /nexus/modules/surface/7358
#NA-HDI load /nexus/modules/sync_channel/7358
load /nexus/modules/transport/7358
load /nexus/modules/uart/7358
load /nexus/modules/video_decoder/7358
#NA-HDI load /nexus/platforms/97400
load /nexus/platforms/97358/build
load /nexus/platforms/97358/include
load /nexus/platforms/97358/src/ucos
load /nexus/platforms/97358/src/bfpga.c
load /nexus/platforms/97358/src/bfpga.h
load /nexus/platforms/97358/src/bfpga_name.c
load /nexus/platforms/97358/src/bfpga_name.h
load /nexus/platforms/97358/src/nexus_platform.c
load /nexus/platforms/97358/src/nexus_platform_97358.c
load /nexus/platforms/97358/src/nexus_platform_config.c
load /nexus/platforms/97358/src/nexus_platform_core.c
load /nexus/platforms/97358/src/nexus_platform_fpga.c
load /nexus/platforms/97358/src/nexus_platform_fpga.h
load /nexus/platforms/97358/src/nexus_platform_frontend.c
load /nexus/platforms/97358/src/nexus_platform_interrupt.c
load /nexus/platforms/97358/src/nexus_platform_module.h
load /nexus/platforms/97358/src/nexus_platform_pinmux.c
load /nexus/platforms/97358/src/nexus_platform_priv.h
load /nexus/platforms/97358/src/nexus_platform_settings.c
load /nexus/platforms/97358/src/nexus_platform_standby.c
load /nexus/platforms/97358/src/nexus_platform_standby_7358.c
load /nexus/platforms/97358/src/nexus_platform_vcxo.c
load /nexus/platforms/97358/src/nexus_platform_version.c
#NA-HDI load /nexus/extensions/frontend/97325/frontend_ext.inc
#NA-HDI load /nexus/modules/frontend/3440
load /nexus/modules/dvb_ci/7358
#NA-HDI load /nexus/modules/surface_compositor
#NA-HDI load /rockford/unittests/nexus

# BSEAV
load /BSEAV/lib/utils
#NA-HDI load /BSEAV/lib/asf
#NA-HDI load /BSEAV/lib/avi
#NA-HDI load /BSEAV/lib/netaccel
load /BSEAV/lib/media
load /BSEAV/lib/bfile
#NA-HDI load /BSEAV/lib/bprofile
#NA-HDI load /BSEAV/lib/bcmplayer
#NA-HDI load /BSEAV/lib/livemedia
#NA-HDI load /BSEAV/lib/divxdrm5
#NA-HDI load /BSEAV/lib/upnp
#NA-HDI load /BSEAV/lib/otfpvr
#NA-HDI load /BSEAV/lib/mlibs
#NA-HDI load /BSEAV/lib/tspsi
load /BSEAV/lib/mpeg2_ts_parse
#NA-HDI load /BSEAV/lib/bwin
#NA-HDI load /BSEAV/lib/zlib
#NA-HDI load /BSEAV/lib/jpeg-6b
#NA-HDI load /BSEAV/lib/libpng
#NA-HDI load /BSEAV/lib/freetype-2.1.5
#NA-HDI load /BSEAV/lib/bcmplayer
#NA-HDI load /BSEAV/lib/libexif-0.6.12
#NA-HDI load /BSEAV/lib/thumbnail
#NA-HDI load /BSEAV/lib/power_standby
#NA-HDI load /BSEAV/lib/subtitle_sync
#NA-HDI load /BSEAV/lib/drm
#NA-HDI load /BSEAV/lib/drmndt
#NA-HDI load /BSEAV/lib/drmnd
#NA-HDI load /BSEAV/lib/playready
#NA-HDI load /BSEAV/linux/driver/floatlib
#NA-HDI load /BSEAV/linux/driver/usermode
#NA-HDI load /BSEAV/linux/driver/power
#NA-HDI load /BSEAV/linux/driver/build/97401
#NA-HDI load /BSEAV/linux/driver/build/97358
#NA-HDI load /BSEAV/linux/driver/build/common
#NA-HDI load /BSEAV/linux/driver/build/usermode
#NA-HDI load /BSEAV/linux/driver/build/Makefile
#NA-HDI load /BSEAV/linux/bin/cheapdebug
#NA_HDI load /BSEAV/build

#Brutus load rules
#NA-HDI load /BSEAV/api/src/magnum
#NA-HDI load /BSEAV/api/src/nexus
#NA-HDI load /BSEAV/api/include
#NA-HDI load /BSEAV/api/build
#NA-HDI load /BSEAV/api/utils
#NA-HDI load /BSEAV/api/examples
#NA-HDI load /BSEAV/api/tests
#NA-HDI load /BSEAV/app/brutus

#NA-HDI load /BSEAV/app/splash
#NA-HDI load /BSEAV/app/splash/common
#NA-HDI load /BSEAV/app/splash/os
#NA-HDI load /BSEAV/app/splash/splashgen
#NA-HDI load /BSEAV/app/splash/splashgen/97358
#NA-HDI load /BSEAV/app/splash/splashrun
#NA-HDI load /BSEAV/app/splash/splashrun/97358
#NA-HDI load /BSEAV/app/thumbnail
#NA-HDI load /BSEAV/app/power
#NA-HDI load /BSEAV/app/standby
#NA-HDI load /BSEAV/app/divx_subtitle

#additional load rules for IP
#NA-HDI load /BSEAV/lib/rtp
#NA-HDI load /nexus/lib/playback_ip
#NA-HDI load /nexus/utils