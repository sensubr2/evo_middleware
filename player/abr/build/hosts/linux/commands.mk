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
CP_OPTIONS := -fRL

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
ifndef NDS_LINT_HOST
  LOCAL_LINT_HOST:=$(shell /bin/uname -o)

  ifeq (Cygwin, $(LOCAL_LINT_HOST))
    NDS_LINT_HOST:=win32
  endif

  ifeq (GNU/Linux, $(LOCAL_LINT_HOST))
    NDS_LINT_HOST:=linux
  endif
endif

ifeq ($(LINT_EXEC_PATH),)
  ifeq ($(NDS_LINT_HOST),win32)
    LINT_EXEC_PATH:= /cygdrive/t/Software/PCLINT/lint8
  else  
    LINT_EXEC_PATH:= $(NDS_LOCAL_TOOLS)
  endif  
endif

ifeq ($(NDS_LINT_HOST),win32)
  override LINT_EXEC_PATH := $(shell /bin/cygpath -u $(LINT_EXEC_PATH))
endif
NDS_ROOT_LINT := $(NDS_ROOT)

ifeq ($(LINT_OPT),)
LINT_OPT:=-zero -u $(LINT_OPT_ADD) -I$(NDS_ROOT_LINT) -I$(NDS_ROOT_LINT)/tools/cots/pclint_win32/$(NDS_CODE_ORIGIN)_Deviations -I$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/lint_tmp_files -I$(NDS_ROOT_LINT)/tools/cots/pclint_win32
endif

ifeq ($(LINT_EXEC),)
  ifeq ($(NDS_LINT_HOST),win32)
    LINT_EXEC:=lint-nt.exe
  else
    LINT_EXEC:=flint
  endif
endif

COMMANDS_LINT:=$(LINT_EXEC_PATH)/$(LINT_EXEC) $(LINT_OPT)

# We check the existence of the LINT executable only once 
# We have to export the variables so they are available all over 
# the different builds
ifneq ($(NDS_CHECK_LINT),YES)
  export NDS_CHECK_LINT=YES
  ifeq (, $(wildcard $(LINT_EXEC_PATH)/$(LINT_EXEC)))
    ifeq (, $(wildcard $(LINT_EXEC_PATH)/LINT-NT.EXE))
      export WARNING_LINT:= PC-LINT will not be run, $(LINT_EXEC_PATH)/$(LINT_EXEC) not available on this machine!
    endif
  endif
endif

##################################################################
# KlockWork command and options.
##################################################################
# Set Regional settings
ifeq (,$(NDS_KW_PATH))
  ifeq (TF,$(NDS_LOCATION))
    NDS_KW_PATH:=/opt/fusion_klocwork/user
  else
    ifeq (UK,$(NDS_LOCATION))
      NDS_KW_PATH:=/srv/klocwork/user
    else
      ifeq (TI,$(NDS_LOCATION))
        NDS_KW_PATH:=/users/softlib/LINUX/3rdparty/kw/user
      else
        ifeq (IN,$(NDS_LOCATION))
          NDS_KW_PATH:=/srv/klocwork/user
        else
          ifeq (KR,$(NDS_LOCATION))
            NDS_KW_PATH:=
          endif
        endif
      endif
    endif
  endif
endif
NDS_KW_EXE:=$(NDS_KW_PATH)/bin/kwinject

COMMANDS_KW:=$(NDS_KW_EXE) -T $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/KW/buildtrace
    
##################################################################
# Find command. -noleaf is required so that the linux find
# command can search a windows directory.
# Syntax is $(call COMMANDS_FIND,<path>,<options>).
##################################################################

COMMANDS_FIND = find $(1) -noleaf $(2)

##################################################################
# End of File.
##################################################################
