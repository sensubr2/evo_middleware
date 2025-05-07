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

COMPONENT_C_FILES := signalEP.cpp

#variable PROJ_NAME_4_AMS will not be updated because, ams_libraries.mk is included after the src.mk in makefile.
#so check with the CUSTOMER var so that for future boxes the same implementation will work.

ifeq ($(CUSTOMER), ViasatPVR)
    COMPONENT_C_FILES += ./$(CUSTOMER)/signalCompactor.cpp 
else
    COMPONENT_C_FILES += ./$(PROJ_NAME)/signalCompactor.cpp 
endif

ifeq ($(PROJ_NAME_4_AMS),ViasatPVR)
    COMPONENT_C_FILES += ./$(PROJ_NAME_4_AMS)/signalState.cpp
else
    COMPONENT_C_FILES += signalState.cpp
endif


###################
# End of Makefile #
###################
