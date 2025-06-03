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
#					Droid Test Frame Work.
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)filelist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)application_version.c

ifeq ($(PROJECT_PARENT),fusion2)
else
	COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/starf22.c
	COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/STARF18.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/STARF20.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/starf24_new.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_20.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_21.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_22.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_23.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_24.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/trade_goth_27.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/lte50543.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/gothsc_u.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/tt0180c_.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/HelveticaForCiscoBold.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)font/HelveticaForCicsoRoman.c
endif

###################
# End of Makefile #
###################
