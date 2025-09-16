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

ifeq ($(DRIVERS_API), cdi)
COMPONENT_C_FILES := 	rsph_cdi.c

#In case rasp mock should be used - remove the comment in makefile from line
#defining MOCK_RASP_DEFINED
ifdef MOCK_RASP_DEFINED
COMPONENT_C_FILES +=	rasp_mock.c raspDbUtl.c
endif

ifeq ($(RASP_MDM_API), mor)
COMPONENT_C_FILES += rasp_mw_mor.c 
else
ifeq ($(RASP_MDM_API), fosh)
COMPONENT_C_FILES += rasp_mw_fosh.c 
endif
endif

else
COMPONENT_C_FILES :=	rsph_ldi.c
endif

ifeq ($(LABRAT),TRUE)
COMPONENT_C_FILES += ../test/labrat/rasp_lrt/src/rasp_ldi_lrt.c
endif


###################
# End of Makefile #
###################
