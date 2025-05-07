#############################################################################
#  Copyright (c) 2005  : CISCO Systems inc
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in CISCO Systems inc. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

ifeq ($(FEATURE_RF4CE_OTA),used)
COMPONENT_C_FILES+=rf4ce_adaptor.cpp
COMPONENT_C_FILES+=rf4ce_dbus_session.cpp
COMPONENT_C_FILES+=rf4ce_dbus_thread.cpp
COMPONENT_C_FILES+=RF4CEGenericServiceAdaptor.cpp
endif

###################
# End of Makefile #
###################
