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

COMPONENT_C_FILES:=			\
		test_main.c			\
		test_xseek.c        \
		test_xstat.c		\
		test_xtruncate.c	\
		test_mount.c

LNX_SRC:=

BSD_SRC:=

WIN_SRC:=
		 
ifeq "$(findstring stbs,$(NDS_PLATFORM))" "stbs"
    COMPONENT_C_FILES+= $(WIN_SRC)
else
    ifeq "$(findstring STBS,$(NDS_PLATFORM))" "STBS"
        COMPONENT_C_FILES+= $(WIN_SRC)
    else
        ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
            COMPONENT_C_FILES+= $(BSD_SRC)
        else
            COMPONENT_C_FILES+= $(LNX_SRC)
        endif
    endif
endif

###################
# End of Makefile #
###################
