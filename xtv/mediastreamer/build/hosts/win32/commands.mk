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
# $Revision: 1.6 $$Author: jerrardm $$Date: 2005/11/01 21:56:07 $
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

COMMANDS_CP    := cp -f
COMMANDS_RM    := rm -f
COMMANDS_RMDIR := rm -Rf
COMMANDS_MV    := mv
COMMANDS_SETENV := export
COMMANDS_LN    := ln -sf

##################################################################
# copy options:
# 	b: backup the existing files
# 	R: recursive copy
# usually people want to use this options when copying in order to avoid "permission denied" errors
##################################################################
CP_OPTIONS := -bR

# mkdir is a cmd.exe built-in command in Windows, so it takes
# precedence over mkdir.exe until you specifically use mkdir.exe
# as the command name, or you turn off command extensions in cmd.exe
# Hence, are we on unix-compatiable or win32?
#

COMMANDS_MKDIR:=mkdir.exe -p

#
# Special version MKDIR that only makes a directory if it
# doesn't already exist.
# TO DO: IS THIS REALLY NEEDED IF -p does the job?
#
COMMANDS_MKDIR_EX = $(if $(wildcard $(1)),,$(COMMANDS_MKDIR) $(1))

##################################################################
# Lint command and options.
##################################################################
ifeq ($(LINT_EXEC_PATH),)
  LINT_EXEC_PATH:= $(NDS_LOCAL_TOOLS)/PCLINT/lint8
endif
override LINT_EXEC_PATH := $(shell /bin/cygpath -u $(LINT_EXEC_PATH))

ifeq ($(LINT_OPT),)
  LINT_OPT:=-zero -u $(LINT_OPT_ADD) -I$(shell /bin/cygpath -m $(NDS_ROOT)) -I$(shell /bin/cygpath -m $(NDS_ROOT))/tools/cots/pclint_win32/$(NDS_CODE_ORIGIN)_Deviations -I$(shell /bin/cygpath -m $(NDS_ROOT))/tools/cots/pclint_win32
endif

ifeq ($(LINT_EXEC),)
  LINT_EXEC:=lint-nt.exe
endif

COMMANDS_LINT:=$(LINT_EXEC_PATH)/$(LINT_EXEC) $(LINT_OPT)

# We check the existence of the LINT executable only once 
# We have to export the variables so they are available all over 
# the different builds
ifneq ($(NDS_CHECK_LINT),YES)
  export NDS_CHECK_LINT=YES
  ifeq (, $(wildcard $(LINT_EXEC_PATH)/$(LINT_EXEC)))
    ifeq (, $(wildcard $(LINT_EXEC_PATH)/LINT-NT.EXE))
      export WARNING_LINT:= PC-LINT will not be run, neither $(LINT_EXEC_PATH)/$(LINT_EXEC) nor LINT-NT.EXE available on this machine!
    endif
  endif
endif


##################################################################
# Find command.
# Syntax is $(call COMMANDS_FIND,<path>,<options>)
##################################################################

COMMANDS_FIND = find $(1) $(2)

#################################################################
# SWIG command and options.
#################################################################

LOCAL_COMMANDS_SWIG_OPTIONS:= -tcl8 -module

COMMANDS_SWIG:= /cots/swigwin-1.3.25_win32/swig $(LOCAL_COMMANDS_SWIG_OPTIONS)

##################################################################
# End of File.
##################################################################
