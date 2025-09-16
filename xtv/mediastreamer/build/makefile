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
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Top level makefile
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.26 $$Author: keithharper $$Date: 2005/10/14 13:57:42 $
#
##############################################################################
######################################################################
#
# Usage:
# To build call this makefile as follows:
# ( the square brackets indicate 'optional', default used if not specified )
# make <make_args>
# <make_args> ::= [NDS_BUILD_PROJECT:=] 
#                 [NDS_STB:=] 
#                 [NDS_PLATFORM:=] 
#                 NDS_BUILD_ROOT:= 
#                 [NDS_HOST:=]
#                 [NDS_BUILD_TYPE:=]
######################################################################
NDS_BUILD_SYSTEM:=FUSION
NDS_MAKE:=$(MAKE)
# Determine host if not explicitly set.

ifndef NDS_HOST
  LOCAL_HOST:=$(shell `which uname` -s)

  ifeq (CYGWIN, $(findstring CYGWIN, $(LOCAL_HOST)))
    NDS_HOST:=win32
  endif

  ifeq (Linux, $(LOCAL_HOST))
    NDS_HOST:=linux
  endif

  ifeq (Darwin, $(LOCAL_HOST))
    NDS_HOST:=mac
  endif
  
#  LOCAL_MSG:= NDS_HOST = $(NDS_HOST)
#  $(call WARNING, LOCAL_MSG)
#  ifndef NDS_HOST
#  endif
endif

ifeq (linux, $(NDS_HOST))
# Find NDS_LOCATION with machine name
# sometimes "uname -n" doesn't retrun the hostname with the domain
# therefore the makefile will check LOCAL_LOCATION and will use "host" command if needed
  LOCAL_LOCATION:=$(shell uname -n | cut -d "." -f 2)
  ifeq ( , $(findstring $(LOCAL_LOCATION),fr il in uk kr))
    LOCAL_LOCATION:=$(shell host `eval hostname`|cut -d "." -f 2|sort -u)
  endif
  ifeq (fr, $(LOCAL_LOCATION))
    NDS_LOCATION:=TF
  else
    ifeq (il, $(LOCAL_LOCATION))
      NDS_LOCATION:=TI
    else
      ifeq (in, $(LOCAL_LOCATION))
        NDS_LOCATION:=IN
      else
        ifeq (uk, $(LOCAL_LOCATION))
          NDS_LOCATION:=UK
        else
          ifeq (kr, $(LOCAL_LOCATION))
            NDS_LOCATION:=KR
          endif
        endif
      endif
    endif
  endif
endif

NDS_HOST_CC:=$(word 1, $(wildcard /usr/bin/gcc /usr/local/bin/gcc /bin/gcc /sbin/gcc))
ifneq (,$(NDS_HOST_CC))
  NDS_HOST_CC:=$(dir $(NDS_HOST_CC))
endif
# Set the shell explicitly. Clearmake on a win32 host 
# will choose dos cmd shell by default.
# -c option allows variables to be passed to bash.
SHELL:=bash -c
ifeq ($(NDS_HOST),win32)
  SHELL:=/bin/bash -c
endif

##################################################################
#
# Tools and compilers can be stored on each region local network 
#
##################################################################

ifeq ($(NDS_LOCAL_TOOLS),)
  ifeq ($(NDS_LOCATION), UK)
    ifeq ($(NDS_HOST), linux)
      NDS_LOCAL_TOOLS := 
    endif
    ifeq ($(NDS_HOST), win32)
      NDS_LOCAL_TOOLS := /cygdrive/t/Software
    endif
  endif

  ifeq ($(NDS_LOCATION), TI)
    ifeq ($(NDS_HOST), linux)
      NDS_LOCAL_TOOLS := /users/softlib/LINUX/lint8
    endif
    ifeq ($(NDS_HOST), win32)
      #NDS_LOCAL_TOOLS := /cygdrive/k
      NDS_LOCAL_TOOLS := /cygdrive/t/Software
    endif
  endif

  ifeq ($(NDS_LOCATION), TF)
    ifeq ($(NDS_HOST), linux)
      NDS_LOCAL_TOOLS := /opt/CMA/bin
    endif
    ifeq ($(NDS_HOST), win32)
      NDS_LOCAL_TOOLS := /cygdrive/n/Projects/Software
    endif
  endif
  
  ifeq (,$(NDS_LOCATION))
    ifeq ($(NDS_HOST), linux)
      NDS_LOCAL_TOOLS := 
    endif
    ifeq ($(NDS_HOST), win32)
	  # t drive has been removed by TF IT => this is a workaround to handle this case
      ifneq (,$(wildcard /cygdrive/t/Software))
        NDS_LOCAL_TOOLS := /cygdrive/t/Software
      else
        NDS_LOCAL_TOOLS := /cygdrive/n/Projects/Software
      endif
    endif
  endif
endif

# Normalise CURDIR
# only available if make version is greater than 3.80
make_ver=$(shell make -v|head -1|rev|cut -d " " -f 1|rev)
ifneq (3.80, $(make_ver))
  CURDIR:=$(realpath $(shell /bin/pwd))
else
  CURDIR:=$(shell /bin/pwd)
endif

include warning.mk
MAKEFILES=$(CURDIR)/warning.mk

ifndef NDS_BUILD_ROOT
  $(error Error, you must specify NDS_BUILD_ROOT:=<unix style filename>)
endif

# Normalise NDS_BUILD_ROOT 
# realpath only works on real fodlers, so we have to create build output folder here (earlier than expected)
# realpath only works with 3.81 or further
ifneq (3.80, $(make_ver))
  LOCAL_BUILD_ROOT:=$(shell echo $(NDS_BUILD_ROOT)|tr -d "\r")
  $(shell mkdir -p $(LOCAL_BUILD_ROOT)) 
  override NDS_BUILD_ROOT:=$(realpath $(LOCAL_BUILD_ROOT))
endif

# Get the current directory:
NDS_ROOT_UNIX:=$(CURDIR)

# P.Thomas 15/Apr/2010
# with make 3.81 on cygwin paths must be in unix style
NDS_ROOT:=$(NDS_ROOT_UNIX)

ifeq (win32, $(NDS_HOST))
  ifneq (,$(findstring :,$(NDS_BUILD_ROOT)))
    $(warning NDS_BUILD_ROOT path must be in unix style (eg: /cydrive/d/build))
    override NDS_BUILD_ROOT:= $(shell cygpath -u $(NDS_BUILD_ROOT))
  endif
endif

# Normalise VOB_ROOT and VOB_ROOT_UNIX
ifneq (3.80, $(make_ver))
  VOB_ROOT:=$(realpath $(NDS_ROOT)/../../..)
  VOB_ROOT_UNIX:=$(realpath $(NDS_ROOT_UNIX)/../../..)
else
  VOB_ROOT:=$(NDS_ROOT)/../../..
  VOB_ROOT_UNIX:=$(NDS_ROOT_UNIX)/../../..
endif

ifndef NDS_PLATFORM
  $(error NDS_PLATFORM not defined on command line. This will cause the build to fail.)
endif

ifndef NDS_BUILD_PROJECT
  ifndef NDS_PROJECT
    LOCAL_MSG := NDS_BUILD_PROJECT not defined on command line. This will cause the build to fail.
    $(call WARNING, LOCAL_MSG)
  else
    NDS_BUILD_PROJECT:=$(NDS_PROJECT)
    LOCAL_MSG := NDS_PROJECT is deprecated, please use NDS_BUILD_PROJECT instead.
    $(call WARNING, LOCAL_MSG)
  endif
else
  ifdef NDS_PROJECT
    LOCAL_MSG := NDS_PROJECT is deprecated, NDS_BUILD_PROJECT takes precedent.
    $(call WARNING, LOCAL_MSG)
  endif
  # If both NDS_PROJECT and NDS_BUILD_PROJECT are defined, NDS_BUILD_PROJECT takes precedent
  override NDS_PROJECT:=$(NDS_BUILD_PROJECT)
endif

NDS_BUILD_TYPE_DEFAULT:=release_dbg

ifeq (,$(findstring /,$(NDS_BUILD_ROOT)))
  $(error Error, use forward slashes in NDS_BUILD_ROOT)
endif

ifeq (linux, $(NDS_HOST))
# On linux multiprocess machines we can enable parallel builds
# But not on incremental builds
  ifeq (YES,$(NDS_USE_PARALLEL_BUILD))
    LOCAL_BUILD_TYPE:=$(NDS_BUILD_TYPE)
    ifeq ($(LOCAL_BUILD_TYPE),)
      LOCAL_BUILD_TYPE:=$(NDS_BUILD_TYPE_DEFAULT)
    endif
    SECONDARY_BUILD:=$(shell find $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/*/ -maxdepth 1 -name $(LOCAL_BUILD_TYPE))
    ifeq (,$(SECONDARY_BUILD))
      NDS_PARALLEL:=$(shell grep 'processor.*:' /proc/cpuinfo|wc -l)
    else
      LOCAL_MSG := $(SECONDARY_BUILD) Running parallel builds on secondary builds does not work. Running normal build.
      $(call WARNING, LOCAL_MSG)
      NDS_PARALLEL:=1
    endif
    ifeq (0,$(NDS_PARALLEL))
      NDS_PARALLEL:=1
    endif
  else
    NDS_PARALLEL:=1
  endif
endif
##################################################################
#
# Detect command-line defines and print a warning if present.
#
##################################################################

ifneq (,$(NDS_DEFINES))
  LOCAL_MSG1:= COMPILER DEFINE PASSED ON COMMAND LINE
  LOCAL_MSG2:= NDS_DEFINES = $(NDS_DEFINES)
  $(call WARNING, LOCAL_MSG1 LOCAL_MSG2)
endif

# These variants for invoking the lint finctionality supported for legacy reasons.
# Recommended invocation is NDS_LINT:=<text||xml>.
ifeq ($(NDS_XML_LINT),on)
  override NDS_LINT:=xml
else
  ifeq ($(NDS_LINT),on)
    override NDS_LINT:=text
  endif
endif

# Check for NDS_TOOLS_ROOT. This can be set on the command line, otherwise it defaults to the value of NDS_ROOT.

ifndef NDS_TOOLS_ROOT
  NDS_TOOLS_ROOT:=$(NDS_ROOT)
endif

# Check the FUSIONOS vob in which the platform is defined
ifeq (,$(NDS_FUSIONOS))
  NDS_FUSIONOS_PRE:=FUSIONOS
  NDS_FUSIONOS_VER:=$(shell find $(VOB_ROOT)/$(NDS_FUSIONOS_PRE)* -maxdepth 1 -name BLD_$(NDS_PLATFORM))
  ifeq (,$(wildcard $(NDS_FUSIONOS_VER)/platform_cfg))
      $(error BLD_$(NDS_PLATFORM) is not in any FUSIONOS vob. Please check your stream configuration, the NDS_PLATFORM value or set NDS_FUSIONOS to the vob the platform resides in)
  else
    NDS_FUSIONOS_VER:= $(subst  /BLD_$(NDS_PLATFORM),,$(NDS_FUSIONOS_VER))
    NDS_FUSIONOS_VER:= $(subst  $(VOB_ROOT)/$(NDS_FUSIONOS_PRE),,$(NDS_FUSIONOS_VER))
    override NDS_FUSIONOS:= $(NDS_FUSIONOS_PRE)$(NDS_FUSIONOS_VER)
  endif
else
  ifeq (,$(wildcard $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg))
    $(error BLD_$(NDS_PLATFORM) is not the $(NDS_FUSIONOS) vob. Please check your stream configuration, the NDS_PLATFORM value or set NDS_FUSIONOS to the vob the platform resides in)
  else
    ifeq (FUSIONOS, $(findstring FUSIONOS, $(NDS_FUSIONOS)))
      NDS_FUSIONOS_PRE:=FUSIONOS
    else
      ifeq (MOROS, $(findstring MOROS, $(NDS_FUSIONOS)))
        NDS_FUSIONOS_PRE:=MOROS
      else
        $(warning NDS_FUSIONOS vobs should either start by FUSIONOS or MOROS. Please check the NDS_PLATFORM value or set NDS_FUSIONOS to the vob the platform resides in)
      endif
    endif
    NDS_FUSIONOS_VER:= $(subst $(NDS_FUSIONOS_PRE),, $(strip $(NDS_FUSIONOS)))
  endif
endif

##################################################################
#
# Set options to be passed to make and call make.
#
##################################################################

ifeq (YES,$(NDS_USE_CCACHE))
  ifeq (3.80, $(make_ver))
    $(warning CCACHE is not available with make 3.80)
    NDS_CCACHE_EXE:=
    override NDS_USE_CCACHE:=NO
  else
    ifeq (,$(NDS_CCACHE_EXE))
      NDS_CCACHE_EXE:=$(NDS_ROOT)/tools/nds/CCACHE/bin/ccache
      ifeq (,$(wildcard $(NDS_ROOT)/tools/nds/CCACHE/bin/ccache))
        $(error ccache is not available. Please create a symlink to BUILD_SYSTEM/CCACHE in your tools/nds)
      endif
    endif
  endif
endif

LOCAL_MAKE_ARGS= --no-builtin-rules
LOCAL_MAKE_ARGS+=NDS_BUILD_SYSTEM=$(NDS_BUILD_SYSTEM)
LOCAL_MAKE_ARGS+=NDS_ROOT=$(NDS_ROOT)
LOCAL_MAKE_ARGS+=NDS_ROOT_UNIX=$(NDS_ROOT_UNIX)
LOCAL_MAKE_ARGS+=NDS_LOCAL_TOOLS=$(NDS_LOCAL_TOOLS)
LOCAL_MAKE_ARGS+=NDS_PLATFORM=$(NDS_PLATFORM)
LOCAL_MAKE_ARGS+=NDS_PROJECT=$(NDS_PROJECT)
LOCAL_MAKE_ARGS+=NDS_BUILD_PROJECT=$(NDS_BUILD_PROJECT)
LOCAL_MAKE_ARGS+=NDS_STB=$(NDS_STB)
LOCAL_MAKE_ARGS+=NDS_BUILD_ROOT=$(NDS_BUILD_ROOT)
LOCAL_MAKE_ARGS+=NDS_HOST=$(NDS_HOST)
LOCAL_MAKE_ARGS+=NDS_MAKE=$(NDS_MAKE)
LOCAL_MAKE_ARGS+=NDS_PARALLEL=$(NDS_PARALLEL)
LOCAL_MAKE_ARGS+=NDS_BUILD_TYPE_DEFAULT=$(NDS_BUILD_TYPE_DEFAULT)
LOCAL_MAKE_ARGS+=NDS_DEFINES="$(NDS_DEFINES)"
LOCAL_MAKE_ARGS+=NDS_LOCATION=$(NDS_LOCATION)
LOCAL_MAKE_ARGS+=COMPONENTS_DIR="$(NDS_ROOT)/components"
LOCAL_MAKE_ARGS+=NDS_TOOLS_ROOT="$(NDS_TOOLS_ROOT)"
LOCAL_MAKE_ARGS+=VOB_ROOT="$(VOB_ROOT)"
LOCAL_MAKE_ARGS+=VOB_ROOT_UNIX="$(VOB_ROOT_UNIX)"
LOCAL_MAKE_ARGS+=NDS_FUSIONOS="$(NDS_FUSIONOS)"
LOCAL_MAKE_ARGS+=NDS_FUSIONOS_PRE="$(NDS_FUSIONOS_PRE)"
LOCAL_MAKE_ARGS+=NDS_FUSIONOS_VER="$(NDS_FUSIONOS_VER)"
LOCAL_MAKE_ARGS+=NDS_USE_CCACHE=$(NDS_USE_CCACHE)
LOCAL_MAKE_ARGS+=NDS_USE_REL_PATHS=$(NDS_USE_REL_PATHS)
LOCAL_MAKE_ARGS+=NDS_CCACHE_EXE=$(NDS_CCACHE_EXE)
LOCAL_MAKE_ARGS+=NDS_HOST_CC=$(NDS_HOST_CC)


##################################################################
#
# KHarper 11/Oct/05
# If 'clean' is a goal, handle it using the rule below.
#
##################################################################
LOCAL_COMMANDS_KW:=
ifneq ($(NDS_KW),)
  include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk
  ifeq (, $(wildcard $(NDS_KW_EXE)))
    $(error klocwork will not be run, $(NDS_KW_EXE) not available on this machine!)
  else
    LOCAL_COMMANDS_KW:=$(COMMANDS_KW)
    $(shell mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/KW)
  endif
endif
MAKECMDGOALS ?= install

LOCAL_GOALS:=$(MAKECMDGOALS)

ifdef LOCAL_GOALS
.PHONY: $(LOCAL_GOALS)
$(LOCAL_GOALS):
	$(LOCAL_COMMANDS_KW) $(MAKE) -$(CCASE_MAKEFLAGS) --directory=projects/$(NDS_BUILD_PROJECT) --print-directory $(LOCAL_MAKE_ARGS) NDS_TARGET:=$@ $@
	@echo $(NDS_BUILD_PROJECT) MAKE COMPLETED
endif
# MAINTENANCE NOTE: --debug option is useful

