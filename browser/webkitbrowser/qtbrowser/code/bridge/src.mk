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
#  Author       :  Shivkumar A
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define Cpp source files for compiling smp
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################


COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoInjectable.cpp
COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoCluster.cpp
COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoIme.cpp
COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoDefaultInjectList.cpp
COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoMemoryProfile.cpp
COMPONENT_C_FILES+=qtbrowser/code/bridge/EvoCustomInjectList.cpp

##Generated files
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoInjectable.h
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoCluster.h
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoIme.h
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoDefaultInjectList.h
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoMemoryProfile.h
COMPONENT_MOC_FILES+=qtbrowser/code/bridge/EvoCustomInjectList.h

###################
# End of Makefile #
###################
