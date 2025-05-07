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
ifneq ($(PROJ_NAME_4_AMS),skyit)
COMPONENT_C_FILES := stateBase.cpp scheduler.cpp notifier.cpp eventProcessor.cpp compactor.cpp utils.cpp observer.cpp
else
COMPONENT_C_FILES := utils.cpp notifier.cpp observer.cpp
endif

ifneq (,$(filter $(PROJ_NAME_4_AMS),directv)) 
ifeq ($(BOXTYPE), pvr)
COMPONENT_C_FILES += ./$(BOXTYPE)/PscClient.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/PscAdapter.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/core/CorePscAdapter.cpp
endif
endif

ifneq (,$(filter $(PROJ_NAME_4_AMS),yes)) 
ifeq ($(BOXTYPE), pvr)
COMPONENT_C_FILES += ./$(BOXTYPE)/PscClient.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/PscAdapter.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/core-DVB/CorePscAdapter.cpp
endif
endif

ifneq (,$(filter $(PROJ_NAME_4_AMS),sky_nz foxtel skyit)) 
ifeq ($(BOXTYPE), pvr)
COMPONENT_C_FILES += ./$(BOXTYPE)/PscClient.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/PscAdapter.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/otv/OtvPscAdapter.cpp
endif
endif

ifeq ($(PROJ_NAME),mor)
ifeq ($(BOXTYPE), pvr)
COMPONENT_C_FILES += ./$(BOXTYPE)/PscClient.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/PscAdapter.cpp 
COMPONENT_C_FILES += ./$(BOXTYPE)/core-DVB/CorePscAdapter.cpp
endif
endif

###################
# End of Makefile #
###################
