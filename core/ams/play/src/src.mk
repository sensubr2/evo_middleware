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
ifneq ($(PROJ_NAME_4_AMS),skyit)
	# not skyit
	COMPONENT_C_FILES := playEP.cpp playState.cpp
	COMPONENT_C_FILES += PlayAdapter.cpp
	ifneq (,$(filter $(PROJ_NAME_4_AMS),DoganXTV DBS Astro EVOLUTION ViasatPVR NewCo videocon AJS IB)) 
		COMPONENT_C_FILES += ./$(PROJ_NAME_4_AMS)/playCompactor.cpp
	else
		ifeq ($(PROJ_NAME),mor)
			# mor
			COMPONENT_C_FILES += ./$(PROJ_NAME)/playCompactor.cpp
		else
			# ...
			COMPONENT_C_FILES += ./$(PROJ_NAME_4_AMS)/playCompactor.cpp
		endif
	endif
else
	# skyit
	COMPONENT_C_FILES := PlayAdapter.cpp
endif

###################
# End of Makefile #
###################
