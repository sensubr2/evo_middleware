#############################################################################
#  Copyright (c) 2014  : NDS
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
#  Author       :  
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define CPP source files for compiling Adaptor bridge of DBUS server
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
#  COMPONENT_C_FILES    Exported list of ".cpp" files to be compiled.
#
##############################################################################

ifneq ($(BUILD_UNIT_TEST), yes)
ifneq (used, $(strip $(FEATURE_ANDROID_SUPPORT)))
COMPONENT_C_FILES:=adaptor_bridge.cpp
endif
endif

###################
# End of Makefile #
###################


