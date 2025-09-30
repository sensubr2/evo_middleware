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



#check that either: (Dynaminc) or (TMS && PROFILE_BASED_ADDRESSING) profiles are defined otherwise take stub
ifeq (FUSION_DYNAMIC_TSA_SUPPORTED ,$(filter FUSION_DYNAMIC_TSA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
		COMPONENT_C_FILES := atm.c
		COMPONENT_C_FILES += atm_memman.c
		COMPONENT_C_FILES += atm_api.c
else
	ifeq (FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED ,$(filter FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
		ifeq (TARGETED_MESSAGING_SERVICE_PROFILE_BASED_ADDRESSING ,$(filter TARGETED_MESSAGING_SERVICE_PROFILE_BASED_ADDRESSING, $(FUSION_PROFILE_DEFINES)))  
			COMPONENT_C_FILES := atm.c
			COMPONENT_C_FILES += atm_memman.c
			COMPONENT_C_FILES += atm_api.c
        else
			COMPONENT_C_FILES := atm_api_stub.c
		endif
	else
		COMPONENT_C_FILES := atm_api_stub.c
	endif
endif 



###################
# End of Makefile #
###################
