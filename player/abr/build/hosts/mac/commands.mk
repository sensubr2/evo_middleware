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
#  File Name    :  commands.mk
#  Version      :  
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script for defining common commands
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.3 $$Author: jerrardm $$Date: 2005/10/21 14:54:05 $
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                         Description
#  ----                         -----------
#  COMMANDS_CP                  NDS implementation of cp shell command
#  COMMANDS_RM                  NDS implementation of rm -f shell command
#  COMMANDS_RMDIR               NDS implementation of rm -Rf shell command
#  COMMANDS_MV                  NDS implementation of mv shell command
#  COMMANDS_MKDIR               NDS implementation of mkdir or mkdir.exe shell command
#  COMMANDS_MKDIR_EX            NDS implementation of mkdir -p shell command
#
##############################################################################
##################################################################
#
# Common Commands which should be used.
#
##################################################################

COMMANDS_CP    := cp
COMMANDS_RM    := rm -f
COMMANDS_RMDIR := rm -Rf
COMMANDS_MV    := mv
COMMANDS_SETENV := export
COMMANDS_LN    := ln -sf

##################################################################
# copy options:
# 	b: backup the existing files
# 	u: do not replace file if newer
# 	R: recursive copy
# 	L: copy the target of the link (useful on linux)
# usually people want to use this options when copying in order to avoid "permission denied" errors
##################################################################
CP_OPTIONS:= -RL

# mkdir is a cmd.exe built-in command in Windows, so it takes
# precedence over mkdir.exe until you specifically use mkdir.exe
# as the command name, or you turn off command extensions in cmd.exe
# Hence, are we on unix-compatiable or win32?
#
ifeq (,$(shell cd))
  COMMANDS_MKDIR :=mkdir -p
else
  COMMANDS_MKDIR :=mkdir.exe -p
endif

#
# Special version MKDIR that only makes a directory if it
# doesn't already exist.
# TO DO: IS THIS REALLY NEEDED IF -p does the job?
#
COMMANDS_MKDIR_EX = $(if $(wildcard $(1)),,$(COMMANDS_MKDIR) $(1))

##################################################################
# Lint command and options.
##################################################################

# We check the existence of the LINT executable only once 
# We have to export the variables so they are available all over 
# the different builds
ifneq ($(NDS_CHECK_LINT),YES)
  export NDS_CHECK_LINT=YES
#  ifeq (, $(wildcard $(LINT_EXEC_PATH)/$(LINT_EXEC)))
#    ifeq (, $(wildcard $(LINT_EXEC_PATH)/LINT-NT.EXE))
      export WARNING_LINT:= No Lint support on Mac
#    endif
#  endif
endif

##################################################################
# Find command. -noleaf is required so that the linux find
# command can search a windows directory.
# Syntax is $(call COMMANDS_FIND,<path>,<options>).
##################################################################

COMMANDS_FIND = find $(1) -noleaf $(2)

##################################################################
# End of File.
##################################################################
