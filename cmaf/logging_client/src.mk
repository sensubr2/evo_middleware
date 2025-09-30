#############################################################################
#  Copyright (c) 2018  : NDS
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
#  Description  :  Script to define C source files for compiling logger client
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

ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
ifeq ($(strip $(FEATURE_ANALYTICS_LOGGER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)logger_dbus_adaptor/logger_dbus_server.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)logger_dbus_init.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)disk_event_logger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)media_event_logger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ppm_event_logger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)misc_event_logger.c
ifeq (used, $(strip $(FEATURE_LINEAR_DAI)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ars_event_logger.c
endif
endif
endif

###################
# End of Makefile #
###################
