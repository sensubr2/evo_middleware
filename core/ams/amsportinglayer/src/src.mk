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
COMPONENT_C_FILES :=
ifneq (,$(filter $(PROJ_NAME_4_AMS),directv dogan yes))
COMPONENT_C_FILES +=  ./core/Timer.cpp ./core/System.cpp
endif

ifneq (,$(filter $(PROJ_NAME_4_AMS),directv dogan yes))
COMPONENT_C_FILES +=  ./core/amsDebug.cpp
endif

ifeq ($(PROJ_NAME_4_AMS),yes)
COMPONENT_C_FILES += ./new.cpp
endif

ifneq (,$(filter $(PROJ_NAME_4_AMS),hot sky_nz foxtel skyit))
COMPONENT_C_FILES += ./otv/Timer.cpp ./otv/System.cpp 
endif

ifeq ($(PROJ_NAME),mor)
COMPONENT_C_FILES +=  ./core/Timer.cpp ./core/System.cpp
endif

###---------------- AmsDebugOutput section ------------------------------###
ifneq (,$(filter $(PROJ_NAME_4_AMS),skyit sky_nz foxtel directv))
ifneq (,$(filter $(NDS_BUILD_TYPE),debug debug_fld debug_selected trace))

ifeq ($(AMS_DEBUG_USE),XDEBUG)
	COMPONENT_C_FILES += ./ams_debug/xdebug/AmsDebugOutput.cpp
endif

ifeq ($(AMS_DEBUG_USE),NON_XDEBUG)
	COMPONENT_C_FILES += ./ams_debug/non_xdebug/AmsDebugOutput.cpp
endif

endif
endif

ifeq ($(PROJ_NAME),mor)
ifneq (,$(filter $(NDS_BUILD_TYPE),debug debug_fld debug_selected))

ifeq ($(AMS_DEBUG_USE),XDEBUG)
	COMPONENT_C_FILES += ./ams_debug/xdebug/AmsDebugOutput.cpp
endif

ifeq ($(AMS_DEBUG_USE),NON_XDEBUG)
	COMPONENT_C_FILES += ./ams_debug/non_xdebug/AmsDebugOutput.cpp
endif

endif
endif


###################
# End of Makefile #
###################
