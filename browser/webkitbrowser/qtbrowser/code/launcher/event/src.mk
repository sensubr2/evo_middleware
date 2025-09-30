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
#  Author       :  Saravanan KR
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

COMPONENT_C_FILES+=qtbrowser/code/launcher/event/EvoKeyEventHandler.cpp
ifeq (used, $(strip $(FEATURE_HID_SUPPORT)))
COMPONENT_C_FILES+=qtbrowser/code/launcher/event/EvoDeviceEventHandler.cpp
endif

COMPONENT_MOC_FILES +=qtbrowser/code/launcher/event/EvoKeyEventHandler.h
ifeq (used, $(strip $(FEATURE_HID_SUPPORT)))
COMPONENT_MOC_FILES +=qtbrowser/code/launcher/event/EvoDeviceEventHandler.h
endif

###################
# End of Makefile #
###################
