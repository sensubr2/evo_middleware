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

COMPONENT_C_FILES := Buffer.cpp Event.cpp 
COMPONENT_C_FILES += InStream.cpp 
COMPONENT_C_FILES += MsgProcessor.cpp 
COMPONENT_C_FILES += OutStream.cpp 
COMPONENT_C_FILES += Queue.cpp 
COMPONENT_C_FILES += StateMachine.cpp 
COMPONENT_C_FILES += Task.cpp
COMPONENT_C_FILES += TocData.cpp
COMPONENT_C_FILES += TocReader.cpp

###################
# End of Makefile #
###################
