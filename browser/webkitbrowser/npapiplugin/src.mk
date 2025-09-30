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

COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/main.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/EvoLegacyPluginInstance.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/videowindow/EvoVideoWindowInstance.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/EvoLegacyPluginScript.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/videowindow/EvoVideoWindowScript.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/EvoNPObjBase.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/EvoPluginUtility.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/services/EvoServiceSelection.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/util/EvoStbInfo.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/ca/EvoCaInfo.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/util/EvoSysUtil.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/videowindow/EvoWkVideo.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/appman/EvoAppman.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/appman/EvoApplication.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/appman/EvoMasterApplication.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/dtvbank/EvoDTVBank.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/keyconfig/EvoKeyConfigurator.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/ipconfig/EvoIPConfig.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/svcenq/EvoServiceEnq.cpp
COMPONENT_C_FILES+=npapiplugin/legacyplugin/code/plugin/legacy/svcenq/EvoServiceInfo.cpp

###################
# End of Makefile #
###################
