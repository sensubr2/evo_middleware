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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

DM2HarmPorting_c_files  = ../DM2HarmPorting/src/HFL_DebugMgr.c  ../DM2HarmPorting/src/HFL_File2XTV.c  ../DM2HarmPorting/src/HFL_OSPorting_POSIX_Memory.c  
DM2HarmPorting_c_files += ../DM2HarmPorting/src/HFL_to_XTV_sem.c  ../DM2HarmPorting/src/NU_DLList.c  ../DM2HarmPorting/src/NU_DLListTools.c

################################################
# FS harmonizer
################################################
ifeq ($(HARM_TYPE), fs)
COMPONENT_C_FILES := harmonizer.c xcom.c xcomsend.c xcomrcv.c harmutil.c filetransfer.c fsmessageparser.c fsbastests.c fsbastestsApi.c
COMPONENT_C_FILES += fslowtests.c fsadvtests.c xtvfsadvtests.c fsautotests.c xhdebug.c castub.c metastubs.c
COMPONENT_C_FILES += xtvserstubs.c devmgrstubs.c tdatestubs.c corestubs.c fsatacmd.c xhdebug_stub.c 

endif

################################################
# Rasp harmonizer
################################################
ifeq ($(HARM_TYPE), rasp)
COMPONENT_C_FILES := harmonizer.c xcom.c xcomsend.c xcomrcv.c harmutil.c filetransfer.c fsmessageparser.c fsbastests.c fsbastestsApi.c
COMPONENT_C_FILES += fslowtests.c fsadvtests.c xtvfsadvtests.c fsautotests.c xhdebug.c castub.c icamecm.c metastubs.c
COMPONENT_C_FILES += raspparser.c rasptest.c xtvliteh.c xhverifier.c destest.c xtvserstubs.c devmgr.c  tdatestubs.c raspautoparser.c fsatacmd.c xhdebug_stub.c  corestubs.c
COMPONENT_C_FILES += $(DM2HarmPorting_c_files)

endif

################################################
# PlayRecord clr harmonizer
################################################
ifeq ($(HARM_TYPE), prclr)
COMPONENT_C_FILES := harmonizer.c xcom.c xcomsend.c xcomrcv.c harmutil.c filetransfer.c fsmessageparser.c fsbastests.c
COMPONENT_C_FILES += fslowtests.c fsadvtests.c xtvfsadvtests.c fsautotests.c xhdebug.c playrecordparser.c xtvliteh.c fsatacmd.c
COMPONENT_C_FILES += rbtest.c xhverifier.c destest.c devmgr.c castub.c xtvserstubs.c tdatestubs.c xhdebug_stub.c  corestubs.c
COMPONENT_C_FILES += $(DM2HarmPorting_c_files) pra.c
ifeq ($(XADS), on)
COMPONENT_C_FILES += pmtparser.c dsm_dummy.c ple_config.c 
#ifeq ($(NDS_PLATFORM), dsnh)
COMPONENT_C_FILES += xlTask.c
ifdef FRAME_HASH
COMPONENT_C_FILES += framehash.c
endif #hash
endif #xads
endif #prclr

################################################
# PlayRecord scr harmonizer
################################################
ifeq ($(HARM_TYPE), prscr)
COMPONENT_C_FILES := harmonizer.c xcom.c xcomsend.c xcomrcv.c harmutil.c filetransfer.c fsmessageparser.c fsbastests.c #fsbastestsApi.c
COMPONENT_C_FILES += fslowtests.c fsadvtests.c xtvfsadvtests.c fsautotests.c xhdebug.c playrecordparser.c xtvliteh.c fsatacmd.c 
COMPONENT_C_FILES += rbtest.c xhverifier.c destest.c devmgr.c castub.c xtvserstubs.c tdatestubs.c xhdebug_stub.c  corestubs.c
COMPONENT_C_FILES += $(DM2HarmPorting_c_files) pra.c  
ifeq ($(XADS), on)
COMPONENT_C_FILES += pmtparser.c dsm_dummy.c ple_config.c 
COMPONENT_C_FILES += xlTask.c
ifdef FRAME_HASH
COMPONENT_C_FILES += framehash.c
endif #FRAME_HASH
endif #XADS
endif #prscr

ifeq ($(NDS_PLATFORM), dsnh)
COMPONENT_C_FILES +=  xtvlite42m.c coredebug.c
endif

ifeq ($(NDS_PLATFORM), dcnt)
COMPONENT_C_FILES +=  xtvlite42m.c coredebug.c
endif

COMPONENT_C_FILES += rbtest.c xhverifier.c destest.c devmgr.c castub.c xtvserstubs.c xhdebug_stub.c
COMPONENT_C_FILES += $(DM2HarmPorting_c_files) pra.c tdatestubs.c

ifneq ($(PDL), on)
COMPONENT_C_FILES += metastubs_alm.c 
endif

ifeq ($(PDL), on)
COMPONENT_C_FILES += core.c harm_pdl.c vod_api.c pdl_tests.c 
ifeq ($(LLT), on)
COMPONENT_C_FILES += llt-pdl.c
endif
endif

ifeq ($(EOF_NOTIFICATION_IS_SUPPORTED), true)					   
COMPONENT_C_FILES += shimmessageparser.c
#else
#$(error platform is $(NDS_PLATFORM))
endif

#default is to run with real verifier
ifndef VERIF
VERIF=real
endif

# LLT mode
ifeq ($(LLT), on)
#COMPONENT_C_FILES += lowleveltests.c llt-streaming.c llt-fs.c msl_srv_avds.c systemconfig_version.c systemconfig_private.c systemconfig.c
COMPONENT_C_FILES += lowleveltests.c llt-streaming.c llt-fs.c
#COMPONENT_C_FILES += lowleveltests.c llt-streaming.c llt-fs.c msl_srv_avds.c
else
COMPONENT_C_FILES += xcomsockglue.c fsbastestsApi.c
endif

ifeq ($(LLT_TESTING), DRM)
COMPONENT_C_FILES += llt_nvram_mock.c
COMPONENT_C_FILES += drm_interface.c
COMPONENT_C_FILES += new_drm_interface.c
COMPONENT_C_FILES += llt_http_connection.c
COMPONENT_C_FILES += dsam_interface.c
COMPONENT_C_FILES +=llt_vgc_sac4_server.c
COMPONENT_C_FILES += llt_vgc_sac4_client.c
COMPONENT_C_FILES += llt_vgc.c
COMPONENT_C_FILES += llt-streaming_GW.c
endif

###################
# End of Makefile #
###################
