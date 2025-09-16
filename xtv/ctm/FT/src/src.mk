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

COMPONENT_C_FILES := ft_int.cpp 
COMPONENT_C_FILES += FTEvent.cpp 
COMPONENT_C_FILES += FTImp.cpp
COMPONENT_C_FILES += FTListenerAdapter.cpp 
COMPONENT_C_FILES += FTSourceSinkFactoryImp.cpp 
COMPONENT_C_FILES += FTTask.cpp 
COMPONENT_C_FILES += FTTransferController.cpp 
COMPONENT_C_FILES += FTTransferProxy.cpp
COMPONENT_C_FILES += FTTransferServant.cpp
COMPONENT_C_FILES += FTUrlSourceSink.cpp

###################
# End of Makefile #
###################
