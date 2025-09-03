#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  Source listing for the Harmonizer Framework.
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
COMPONENT_C_FILES := 
COMPONENT_C_FILES += src/CDL_Debug.c
COMPONENT_C_FILES += src/CDL_DeviceManager.c
COMPONENT_C_FILES += src/CDL_ComplexServices.c
COMPONENT_C_FILES += src/CDL_ParameterBag.c
COMPONENT_C_FILES += src/CDL_proxy.c
COMPONENT_C_FILES += src/CDL_Tuner.c
COMPONENT_C_FILES += src/CDL_Decode.c
COMPONENT_C_FILES += src/CDL_Demux.c
COMPONENT_C_FILES += src/CDL_BackEnd.c
COMPONENT_C_FILES += src/cdl_hardcoded.c

###################
# End of Makefile #
###################
