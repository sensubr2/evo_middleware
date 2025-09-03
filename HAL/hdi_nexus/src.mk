COMPONENT_C_FILES := interface.c
COMPONENT_C_FILES += shim_nvram.c
#COMPONENT_C_FILES += smartcard.c
ifneq ($(FEATURE_VGC_SESSION_SUPPORT),used)
COMPONENT_C_FILES += verifier_stubs.c
endif
COMPONENT_C_FILES += hdi_nexus_test.c

COMPONENT_C_FILES += base/hdidrive.c
COMPONENT_C_FILES += base/hdisys.c
COMPONENT_C_FILES += base/ntimer.c
COMPONENT_C_FILES += base/qchdi.c

COMPONENT_C_FILES += frontend/hdifront.c
COMPONENT_C_FILES += frontend/hdifront_sat.c
COMPONENT_C_FILES += frontend/hdifront_sat_lnb.c
COMPONENT_C_FILES += frontend/hdifront_cable.c

COMPONENT_C_FILES += demux/hdidemux.c

COMPONENT_C_FILES += sectn/hdisectn.c

COMPONENT_C_FILES += board/97358/bsp/bspcfg.c
COMPONENT_C_FILES += board/common/bsp/bcmtaskmgr.c

COMPONENT_C_FILES += video/hdivideo.c

COMPONENT_C_FILES += audio/hdiaudio.c

#COMPONENT_C_FILES += mock_live_stream.c
COMPONENT_C_FILES += osw_fs_mount.c
COMPONENT_C_FILES += hdi_droid/testsuite.c
COMPONENT_C_FILES += hdi_droid/testsuites/av/suite_av.c
COMPONENT_C_FILES += hdi_droid/testsuites/av/av_testcase.c
COMPONENT_C_FILES += hdi_droid/testsuites/frontend/suite_frontend.c
COMPONENT_C_FILES += hdi_droid/testsuites/frontend/frontend_testcase.c
COMPONENT_C_FILES += hdi_droid/testsuites/demux/suite_demux.c
COMPONENT_C_FILES += hdi_droid/testsuites/demux/demux_testcase.c

