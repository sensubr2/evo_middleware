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
#  Author       :  Vinod Kumar Mishra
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

NF_SOURCE_C_FILES:=
NF_SOURCE_C_FILES+=/..${SRC_DIR}/main.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/EvoLegacyPluginInstance.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/videowindow/EvoVideoWindowInstance.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/EvoLegacyPluginScript.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/videowindow/EvoVideoWindowScript.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/EvoPluginUtility.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/services/EvoServiceSelection.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/util/EvoStbInfo.cpp
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/IPConfig.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/ca/EvoCaInfo.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/util/EvoSysUtil.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/videowindow/EvoWkVideo.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/appman/EvoAppman.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/appman/EvoApplication.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/appman/EvoMasterApplication.cpp
NF_SOURCE_C_FILES+=/..${SRC_DIR}/plugin/legacy/dtvbank/EvoDTVBank.cpp
