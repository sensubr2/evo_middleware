#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################
COMPONENT_C_FILES:=apisvm.c
COMPONENT_C_FILES+=compctrl.c
COMPONENT_C_FILES+=dec_cons.c
COMPONENT_C_FILES+=fav_hndl.c
COMPONENT_C_FILES+=file_hdl.c
COMPONENT_C_FILES+=fro_prod.c
COMPONENT_C_FILES+=hdwrctrl.c
COMPONENT_C_FILES+=ip_prod.c
COMPONENT_C_FILES+=null_con.c
COMPONENT_C_FILES+=pmt_plbk.c
COMPONENT_C_FILES+=pmt_recd.c
COMPONENT_C_FILES+=pscsvm.c
COMPONENT_C_FILES+=res_mang.c
COMPONENT_C_FILES+=nwf_prod.c

ifeq ($(FEATURE_DCSS_REPROGRAMMING),used)
COMPONENT_C_FILES+=dcss_reprogram.c
endif

COMPONENT_C_FILES+=res_mang_extn.c
ifeq ($(findstring CORE_CONFIG_TABLE_ARRAY,$(COMPONENT_CC_DEFINES)),CORE_CONFIG_TABLE_ARRAY)
COMPONENT_C_FILES+=svmconfigtable.c
endif
ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_C_FILES+=core_diag.c
endif

ifeq ($(FEATURE_SATCR),used)
COMPONENT_C_FILES+=satcr.c
endif
COMPONENT_C_FILES+=servctrl.c
COMPONENT_C_FILES+=stepscan.c
COMPONENT_C_FILES+=svmaudio.c
ifeq ($(FEATURE_CLOSED_CAPTIONS),used)
COMPONENT_C_FILES+=svmccaps.c
endif
COMPONENT_C_FILES+=svmdiags.c
COMPONENT_C_FILES+=svmdsmcc.c
COMPONENT_C_FILES+=svmlsd.c
COMPONENT_C_FILES+=svmmain.c
COMPONENT_C_FILES+=svmnvram.c
COMPONENT_C_FILES+=svmopctl.c
COMPONENT_C_FILES+=svmsub.c
COMPONENT_C_FILES+=svmtask.c
COMPONENT_C_FILES+=svmtrig.c
COMPONENT_C_FILES+=svmttext.c
COMPONENT_C_FILES+=svmvideo.c
COMPONENT_C_FILES+=tngtable.c
COMPONENT_C_FILES+=xconn.c

COMPONENT_C_FILES+=ipsthdlr.c

ifeq ($(findstring ENABLE_NWFILE_PLAYBACK,$(COMPONENT_CC_DEFINES)),ENABLE_NWFILE_PLAYBACK)
COMPONENT_C_FILES+=private_data.c
endif
ifeq ($(FEATURE_USER_PRIVATE_DATA_SUPPORT),used)
COMPONENT_C_FILES+=svmprivdata.c
endif

ifeq ($(FEATURE_DRM_ABR_LINEARTV),used)
COMPONENT_C_FILES+=svmdrm.c
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_C_FILES+=svmdrm.c
COMPONENT_C_FILES+=svm_remote_device.c
COMPONENT_C_FILES+=svm_client.c
COMPONENT_C_FILES+=network_cons.c
COMPONENT_C_FILES+=svmhnsm.c
COMPONENT_C_FILES+=svm_play_to_http.c
endif

ifeq ($(FEATURE_MEDIA_GATEWAY_CLIENT),used)
COMPONENT_C_FILES+=svmdrm.c
COMPONENT_C_FILES+=svmhnsm.c
endif

ifeq ($(FEATURE_VG_SESSION_SUPPORT),used)
COMPONENT_C_FILES+=svmvgss.c
COMPONENT_C_FILES+=svmdrm.c
endif

ifeq ($(FEATURE_CONTENT_STREAMING),used)
COMPONENT_C_FILES+=svmdrm.c
endif

# VOD files
COMPONENT_C_FILES+=svmplayr.c
COMPONENT_C_FILES+=svmip.c

ifeq ($(FEATURE_IP_VOD),used)
ifneq ($(DRIVERS_API),cdi)
COMPONENT_C_FILES+=pfm.c
endif
endif

# Network Player files
ifeq ($(findstring ENABLE_NWFILE_PLAYBACK,$(COMPONENT_CC_DEFINES)),ENABLE_NWFILE_PLAYBACK)
COMPONENT_C_FILES+=nwctrl.c
endif

ifeq (used, $(SOURCE_HDTV))
COMPONENT_C_FILES+=ed_blkmp.c
COMPONENT_C_FILES+=ed_diext.c
COMPONENT_C_FILES+=ed_edid.c
COMPONENT_C_FILES+=ed_tiext.c
COMPONENT_C_FILES+=hdtv.c
endif

COMPONENT_C_FILES+=hdtvapi.c

ifeq ($(FEATURE_MHC_SUPPORT), used)
COMPONENT_C_FILES+=svmmhc.c
endif


COMPONENT_C_FILES+=eitscan.c

COMPONENT_C_FILES+=utiltask.c
COMPONENT_C_FILES+=utildns.c
COMPONENT_C_FILES+=utilping.c

COMPONENT_C_FILES+=svmar.c

ifeq ($(FEATURE_MHSI_SUPPORT), used)
COMPONENT_C_FILES+=svmmhsi.c
endif

ifeq ($(CMAF_2_0),ON)
COMPONENT_C_FILES+=svmsdlm.c
endif

# For Default Context Info
COMPONENT_C_FILES+=context.c

ifeq ($(DVBT2_CUNIT_TEST),used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/test/dvbt2_test/src.mk
endif

ifeq ($(FEATURE_CONTENT_STREAMING),used)
COMPONENT_C_FILES+=transcoder.c
COMPONENT_C_FILES+=svm_play_to_http.c
COMPONENT_C_FILES+=svm_remote_device.c
COMPONENT_C_FILES+=tran_cons.c
COMPONENT_C_FILES+=svm_client.c
endif

ifeq ($(FEATURE_SYNC_AND_GO),used)
COMPONENT_C_FILES+=transcoder.c
COMPONENT_C_FILES+=svm_play_to_http.c
COMPONENT_C_FILES+=svm_remote_device.c
COMPONENT_C_FILES+=tran_cons.c
COMPONENT_C_FILES+=pseudo_xconn.c
COMPONENT_C_FILES+=dummy_cons.c
COMPONENT_C_FILES+=svmdrm.c
COMPONENT_C_FILES+=svm_client.c
endif

ifeq ($(FEATURE_DRM_ABR_VOD),used)
COMPONENT_C_FILES+=svmdrm.c
endif


ifeq ($(FEATURE_PVR_WITH_DRM),used)
COMPONENT_C_FILES+=svmdrm.c
endif

ifeq ($(RCE_CUNIT_TEST),used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/servmon/test/GrabScreen_test/src.mk
endif


ifeq ($(FEATURE_IP_HEARTBEAT_SUPPORT),used)
COMPONENT_C_FILES+=svm_ip_heartbeat.c
endif

ifeq (used, $(strip $(FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST)))
COMPONENT_C_FILES+=svmhybrid.c
endif

ifeq (used, $(strip $(FEATURE_SUBTITLE_TRANSCODING)))
COMPONENT_C_FILES+=svmcaptrans.c
endif

ifeq ($(FEATURE_ENC),used)
COMPONENT_C_FILES+=svmenc.c
endif

ifeq ($(findstring ENABLE_SVM_LDAI_SUPPORT,$(COMPONENT_CC_DEFINES)),ENABLE_SVM_LDAI_SUPPORT)
COMPONENT_C_FILES+=svmldai.c
endif

ifeq ($(FEATURE_DAI_SCD),used)
COMPONENT_C_FILES+=svm_xcon_resmon.c
endif

### BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN
### PURPOSE: Support SCD xconnection with DEMUX_SHARING
ifeq ($(IRIS_DATA_FILTER_ON_SCD_XCONN),used)
COMPONENT_C_FILES+=svm_xcon_resmon.c
endif
### END_IRIS_DATA_FILTER_ON_SCD_XCONN

ifeq ($(FEATURE_IBSI_RMD),on)
COMPONENT_C_FILES+=svmrmd.c
endif

ifeq ($(FEATURE_ONEWAY_RECOMMENDATIONS),used)
COMPONENT_C_FILES+=svmrmd.c
endif
ifeq ($(FEATURE_USB_CAM),used)
COMPONENT_C_FILES+=usb_cam.c
endif

ifeq ($(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT), used)
COMPONENT_C_FILES+=svmipcdld.c
endif

ifeq ($(findstring ENABLE_HOME_TS_UPDATE,$(CORE_CONFIGURATION_DEFINES)),ENABLE_HOME_TS_UPDATE)
COMPONENT_C_FILES+=svmhtupdate.c
endif
###################
# End of Makefile #
###################
