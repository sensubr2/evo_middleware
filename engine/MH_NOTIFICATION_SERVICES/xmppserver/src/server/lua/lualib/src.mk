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


COMPONENT_C_FILES :=  src/lapi.c src/lcode.c src/ldebug.c src/ldo.c src/ldump.c src/lfunc.c 	\
					  src/lgc.c src/llex.c src/lmem.c src/lobject.c src/lopcodes.c src/lparser.c 	\
					  src/lstate.c src/lstring.c src/ltable.c src/ltm.c src/lundump.c src/lvm.c 	\
					  src/lzio.c src/lauxlib.c src/lbaselib.c src/ldblib.c src/liolib.c src/lmathlib.c 	\
					  src/loslib.c src/ltablib.c src/lstrlib.c src/loadlib.c src/linit.c src/bit.c


					  
###################
# End of Makefile #
###################
