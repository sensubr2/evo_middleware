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

COMPONENT_C_FILES+=jspa/code/EvoJspa.cpp
COMPONENT_C_FILES+=jspa/code/amp/EvoAMPInjectable.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoSystemInjectable.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoVideoControl.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoHdmi.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoStbData.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoActiveSystemContext.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoCardData.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoUpnpData.cpp
COMPONENT_C_FILES+=jspa/code/system/EvoIPStatus.cpp
COMPONENT_C_FILES+=jspa/code/appmgr/EvoAppmgrInjectable.cpp
COMPONENT_C_FILES+=jspa/code/filesystem/EvoFileSystemInjectable.cpp
COMPONENT_C_FILES+=jspa/code/filesystem/EvoFileSystemUtils.cpp

##Generated files
COMPONENT_MOC_FILES+=jspa/code/EvoJspa.h
COMPONENT_MOC_FILES+=jspa/code/amp/EvoAMPInjectable.h
COMPONENT_MOC_FILES+=jspa/code/system/EvoSystemInjectable.h
COMPONENT_MOC_FILES+=jspa/code/appmgr/EvoAppmgrInjectable.h
COMPONENT_MOC_FILES+=jspa/code/filesystem/EvoFileSystemInjectable.h
###################
# End of Makefile #
###################
