#############################################################################
#  Copyright (c) 2014  : CISCO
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
#  Author       :  Anbalagan R
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling Memory sub module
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
ifneq ($(strip $(FEATURE_CMAF_2_0)), used)
COMPONENT_C_FILES+=browser/code/memory/bz_app_memory_info_updater.cpp
COMPONENT_C_FILES+=browser/code/memory/bz_app_memory_monitor.cpp
endif
###################
# End of Makefile #
###################
