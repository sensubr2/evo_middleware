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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile xdebug component C
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this componen
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR := ../..

#ifneq ($(PROJ_NAME),mor) # we're in new env (DirecTV)

COMPONENT_NAME := xtvharm_g4_$(HARM_TYPE)
include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************


#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := FILETRANSFER_LIB FSTEST_LIB PHASE_3_1 USING_TDATE HARM_POWER_STATE_SUPPORT DBG_VIA_XTV_HARM_TRACE MDI_SUPPORT_AUDIO_ONLY
COMPONENT_CC_DEFINES_DEBUG := XH_DBG_NORM XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE  XDEBUG_LEVEL_CAUTION_ENABLE XDEBUG_LEVEL_MILESTONE_ENABLE XDEBUG_LEVEL_LOW_REPORT_ENABLE XDEBUG_LEVEL_HIGH_REPORT_ENABLE XDEBUG_LEVEL_ALL_OLD_ENABLE XDEBUG_LEVEL_MSG_ENABLE XDEBUG_LEVEL_API_ENABLE XDEBUG_LEVEL_EVN_ENABLE

COMPONENT_CC_DEFINES_RELEASE := XH_DBG_NORM XDEBUG_LEVEL_FATAL_ENABLE XDEBUG_LEVEL_ERROR_ENABLE XDEBUG_LEVEL_WARNING_ENABLE  XDEBUG_LEVEL_CAUTION_ENABLE XDEBUG_LEVEL_MILESTONE_ENABLE XDEBUG_LEVEL_LOW_REPORT_ENABLE XDEBUG_LEVEL_HIGH_REPORT_ENABLE XDEBUG_LEVEL_ALL_OLD_ENABLE XDEBUG_LEVEL_MSG_ENABLE XDEBUG_LEVEL_API_ENABLE XDEBUG_LEVEL_EVN_ENABLE

ifeq ($(HARM_TYPE), fs)		
COMPONENT_CC_DEFINES += HARM_FS WITH_FS_RETURN_CALLED_API
endif

################################################
# Rasp harmonizer
################################################
ifeq ($(HARM_TYPE), rasp)
COMPONENT_CC_DEFINES += HARM_RASP WITH_FS_RETURN_CALLED_API RASPTEST_LIB
COMPONENT_CC_DEFINES += XTV_HARMONIZER_LEGACY
COMPONENT_CC_DEFINES += NO_DATAMGR_SQL

endif

################################################
# PlayRecord clr harmonizer
################################################
ifeq ($(HARM_TYPE), prclr)
COMPONENT_CC_DEFINES += HARM_PLAYREC_CLR WITH_FS_RETURN_CALLED_API DES_TEST_LIB PLAYRECORD_TEST_LIB INC_METADATA
COMPONENT_CC_DEFINES += XTV_HARMONIZER_LEGACY
COMPONENT_CC_DEFINES += NO_DATAMGR_SQL
COMPONENT_CC_DEFINES += SCRIPT_APPLICATION
#COMPONENT_CC_DEFINES += PRA
endif

################################################
# PlayRecord scr harmonizer
################################################
ifeq ($(HARM_TYPE), prscr)
COMPONENT_CC_DEFINES += HARM_PLAYREC_SCR WITH_FS_RETURN_CALLED_API DES_TEST_LIB PLAYRECORD_TEST_LIB INC_METADATA  
COMPONENT_CC_DEFINES += XTV_HARMONIZER_LEGACY
COMPONENT_CC_DEFINES += NO_DATAMGR_SQL
COMPONENT_CC_DEFINES += SCRIPT_APPLICATION
#ifneq ($(FEATURE_DRM_OTT_SUPPORT),used)  
COMPONENT_CC_DEFINES +=INC_VERIFIER
#endif
#COMPONENT_CC_DEFINES += PRA
endif

ifdef FRAME_HASH
COMPONENT_CC_DEFINES += HARM_CONFIG_HASH_FRAMES
endif

ifeq ($(NDS_BUILD_TYPE), debug)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) 
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG)
endif
ifeq ($(NDS_BUILD_TYPE), release)
   COMPONENT_CC_DEFINES += XDEBUG_CONFIG_DIRECT_PRINTF=printf 
   COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_RELEASE)
endif

# LLT mode
ifeq ($(LLT), on)
    COMPONENT_CC_DEFINES += HARMONIZER_CONFIG_NO_COMMUNICATION
    COMPONENT_CC_DEFINES += HARMONIZER_CONFIG_LLT_ON
ifeq ($(PROJ_NAME), mor)
    COMPONENT_CC_DEFINES += HARMONIZER_CONFIG_STUB_COMMUNICATION
endif
else
ifeq ($(PROJ_NAME), mor)
    COMPONENT_CC_DEFINES += IP_ADDRESS_PLATFORM SOCKET_GLUE_SERVER
endif

endif

ifeq ($(TARGET), enzkb3)
ifeq ($(OTT), on)
 COMPONENT_CC_DEFINES+=LLT_OTT_DRM_PLATFORM
endif

endif

ifeq ($(TARGET), nophb1)
 COMPONENT_CC_DEFINES+=LLT_NEWCO_DRM_PLATFORM
endif

ifeq ($(SGW), used)
    COMPONENT_CC_DEFINES+=LLT_NEWCO_PLATFORM_SGW
endif

ifeq ($(LINEARTV_DRM), on)
    COMPONENT_CC_DEFINES+=LLT_LINEARTV_DRM_PLATFORM
endif

ifeq ($(VOD_DRM), on)
    COMPONENT_CC_DEFINES+=LLT_VOD_DRM_PLATFORM
endif

ifeq ($(SMOOTH_STREAMING), on)
    COMPONENT_CC_DEFINES+=LLT_MS_SMOOTH_STREAMING_PLATFORM
endif

ifeq ($(MediaGateway), on)
    COMPONENT_CC_DEFINES += LLT_MGW  
    COMPONENT_CC_DEFINES += LLT_MGW_PLATFORM
    OMPONENT_CC_DEFINES +=MGW_SERVER	
endif

ifeq ($(IPClient), on)
    COMPONENT_CC_DEFINES += LLT_MGW    
    COMPONENT_CC_DEFINES += LLT_IP_CLIENT
    COMPONENT_CC_DEFINES += LLT_IP_CLIENT_PLATFORM
    COMPONENT_CC_DEFINES +=MGW_CLIENT
endif

ifeq ($(EOF_NOTIFICATION_IS_SUPPORTED), true)
    COMPONENT_CC_DEFINES += EOF_NOTIFICATION_IS_SUPPORTED    
endif

ifeq ($(LLT_STRESS), on)
    COMPONENT_CC_DEFINES += LLT_STRESS    
endif

ifeq  ($(LLT_TESTING), NON_TS)
    COMPONENT_CC_DEFINES += LLT_NON_TS  
else ifeq ($(LLT_TESTING), OTT)
   COMPONENT_CC_DEFINES += LLT_OTT
else ifeq   ($(LLT_TESTING), MEDIA_SHARE)
	COMPONENT_CC_DEFINES +=LLT_MEDIA_SHARE
else ifeq ($(LLT_TESTING), DTT)
   COMPONENT_CC_DEFINES += LLT_DTT 
else ifeq ($(LLT_TESTING), DRM)
	COMPONENT_CC_DEFINES +=LLT_DRM  
	ifeq ($(FEATURE_VG_SESSION_SUPPORT),used)
    		COMPONENT_CC_DEFINES += LLT_VGV_DRM
	else
    		COMPONENT_CC_DEFINES += LLT_VERIFIER_DRM
	endif
endif   
ifeq ($(LLT_INDEPENDENT_FLM),true)
     COMPONENT_CC_DEFINES +=INDEPENDENT_FLM
endif


ifeq ($(FEATURE_DRM_OTT_SUPPORT),used) 
    COMPONENT_CC_DEFINES += LLT_DRM_OTT
endif

ifeq ($(FEATURE_DRM_PLAYREADY_SUPPORT),used)
    COMPONENT_CC_DEFINES += LLT_DRM_PLAYREADY
endif

# Specific customizations [that can't go in platforms/harm_*.mk]
ifeq ($(PROJ_NAME), mor)
       #  ifeq ($(LLT_TESTING), OTT) 
       #     COMPONENT_CC_DEFINES += VERIFIER_IMPLEMENTS_METACA_CONTROLFUNCTION UCOS MOR_PLATFORM
	    #COMPONENT_CC_DEFINES += INCLUDE_GET_POSITION_API
	# else 
        ifeq ($(VERIF), stub) 
		COMPONENT_CC_DEFINES +=  UCOS MOR_PLATFORM
		COMPONENT_CC_DEFINES += INCLUDE_GET_POSITION_API
	else ifeq ($(VERIF), harm)
		COMPONENT_CC_DEFINES +=  UCOS MOR_PLATFORM
		COMPONENT_CC_DEFINES += INCLUDE_GET_POSITION_API
	else
		COMPONENT_CC_DEFINES += VERIFIER_IMPLEMENTS_METACA_CONTROLFUNCTION UCOS MOR_PLATFORM
		COMPONENT_CC_DEFINES += INCLUDE_GET_POSITION_API
	endif
endif
ifeq ($(NO_VERIFIER_INIT),true)

	COMPONENT_CC_DEFINES += NO_VERIFIER_INIT

endif 
ifeq ($(TARGET), vtppb1)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_VTPPB1
else ifeq ($(TARGET), vtppb3)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_VTPPB3
else ifeq ($(TARGET), vtpsb1)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_VTPSB1	
else ifeq ($(TARGET), dspab1)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_DSPAB1
else ifeq 	($(TARGET), dspab2)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_DSPAB2
else ifeq 	($(TARGET), enpab2)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_DSPAB2	
else ifeq       ($(TARGET), tcpkb1)
        COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_TCPKB1
else ifeq       ($(TARGET), enppb5)
        COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_ENPPB5	
else ifeq       ($(TARGET), enzkb3)
        COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_ENZKB3			
endif
ifeq ($(NDS_PLATFORM), fbop)
	COMPONENT_CC_DEFINES += LLT_CONFIG_PLATFORM_FBOP
endif

ifeq ($(LLT_CLIENT), MS_CUNIT)
	COMPONENT_CC_DEFINES += MS_CUNIT_CLIENT
endif

COMPONENT_CC_DEFINES += SAT_FRONTEND_SUPPORTED

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_PROJECT), mor)
COMPONENT_INCLUDE_PATHS := $(NDS_ROOT)/HARM_G4/core/include
ifeq ($(XADS), on)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi2cdi_shim/inc
endif
else
COMPONENT_INCLUDE_PATHS := $(NDS_ROOT)/HARM_G4/opentv/include
endif
COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvlite/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/DRMA/include
ifeq ($(PDL), on)
//COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/impexp/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/impexp/src/index_converter/inc
COMPONENT_CC_DEFINES += PDL
endif
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM_TREE)/$(NDS)/include
COMPONENT_INCLUDE_PATHS += ../DM2HarmPorting/inc
COMPONENT_INCLUDE_PATHS += ../../DataMgrScriptLoader/inc
COMPONENT_INCLUDE_PATHS += ../../DataMgr/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../MHC_HDI4/INC

ifeq ($(XADS), on)
COMPONENT_CC_DEFINES += XTVSER_FEATURE_XADS
COMPONENT_CC_DEFINES += SOCKET_GLUE_SERVER
endif

ifeq ($(XADS), on)
COMPONENT_CC_DEFINES += XTVSER_FEATURE_XADS
COMPONENT_CC_DEFINES += SOCKET_GLUE_SERVER
endif

ifeq ($(NDS_PLATFORM), dsnh)
#COMPONENT_CC_DEFINES += OLD_XTVLITE
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../DTV_INTERFACES/DTV_i_HDI
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../KERNEL/i_KERNEL_2_3/kernel3
ifeq ($(XADS), on)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../XTV_High_Level_VOB/DSM/inc/so
endif
ifdef FRAME_HASH
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../XTV_Tools_VOB/xads_dtv_drivers/hdi/device/include
endif
endif

ifeq ($(NDS_PLATFORM), dcnt)
#COMPONENT_CC_DEFINES += OLD_XTVLITE
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../DTV_INTERFACES/DTV_i_HDI
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../KERNEL/i_KERNEL_2_3/kernel2
ifeq ($(XADS), on)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../XTV_High_Level_VOB/DSM/inc/so
endif
ifdef FRAME_HASH
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../../XTV_Tools_VOB/xads_dtv_drivers/hdi/device/include
endif
endif

ifeq ($(PROJ_NAME), mor)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ucos_wrap/inc
ifeq ($(XADS), on)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/dsm/inc/so
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/dsm/inc/dsmc
endif
endif
#else  # ($(PROJ_NAME) == "mor") => we're in old (MOR) env

#include old_mor_src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
#COMPONENT_NAME := xtvharm_g4 ilya check this doesn't break the build
#COMPONENT_NAME := xtvharm_g4
#*********************************************************
# Compiler defines for this component
#*********************************************************


#COMPONENT_CC_DEFINES := $(CPPFLAGS_HARM)

# TODO -- might need to add
#CORE_SCTE_API=true
#ifeq ($(CORE_SCTE_API), true)
#COMPONENT_CC_DEFINES += CORE_FOR_SCTE
#endif

COMPONENT_CC_DEFINES += HDISHIM_USED

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS := ../inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
#TODO IFDEF XADS for three lines below 
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mdi/inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/dsm/inc/so
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/dsm/inc/dsmc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/verifier/include
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvlite/inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ucos_wrap/inc

#endif

.PHONY: copy_config
copy_config: all
		echo "++++++++++++ Copying cfg files from Xtvhamg4++++++++++++++++++++++"
ifeq ($(LLT_TESTING),DRM)
		cp -fv ./LLT_DRM.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/bin
		cp -fv ./sac4.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
endif   
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


