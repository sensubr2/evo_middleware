##############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  setenv.mk
#  Type of file :  makefile
#  Description  :  Makefile to setup environment for linux builds.
##############################################################################
#
#  Modification History
#  --------------------
#
#  $Revision: 1.11 $$Author: ttsuriel $$Date: 2013/05/01
#
##############################################################################
# 
# NOTE: Variables defined in the makefile over-ride those defined in
# the environment.
#
# Variables in 'make' can come from the environment in which 'make' is run.  
# Every environment variable that 'make' sees when it starts up
# is transformed into a 'make' variable with the same name and value.
# But an explicit assignment in the makefile, or with a command
# argument, overrides the environment.  
# (If the `-e' flag is specified, then values from the environment 
# override assignments in the makefile.)
#
##############################################################################

##############################################################################
# MANDATORY VARIABLES
# PLEASE UPDATE THE FOLLOWING VALUES
##############################################################################
PLATFORM_ROOT := $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/linux

JAVA_HOME := $(VOB_ROOT)/SYSTEM_BIN/j2sdk_1.4.2_linux

ifeq ($(COMPILER_ROOT),)
    COMPILER_ROOT := $(PLATFORM_ROOT)/compiler/<compiler component>
endif


PATH := $(JAVA_HOME)/bin:/bin:/usr/bin:$(COMPILER_ROOT)/bin:$(COMPILER_ROOT)/nds/bin

PLATFORM_LIB_PREFIX := lib
PLATFORM_LIB_SUFFIX := .a
PLATFORM_LIB_DYN_SUFFIX := .so

ifneq ($(NDS_PLATFORM_ENDIAN),)
  ifneq ($(NDS_PLATFORM_ENDIAN),LittleEndian)
    ifneq ($(NDS_PLATFORM_ENDIAN),BigEndian)
        $(error NDS_PLATFORM_ENDIAN value must be set to LittleEndian or BigEndian)
    endif
  endif
else
  NDS_PLATFORM_ENDIAN := LittleEndian
endif

# CPU architecture such as arm, mips etc. This will be useful to compile the kernel.
ARCH := mips

# Toolchain prefix 
# Very useful for compiling open-source applications, libraries and also the Linux Kernel
# Examples, 
# when the toolchain is "arm-linux-none-gcc" COMPILER_PREFIX should be "arm-linux-none"
# when the toolchain is "mipsel-linux-uclibc-gcc" COMPILER_PREFIX should be "mipsel-linux-uclibc"
COMPILER_PREFIX :=

# "version" must be updated according to the vesion directory
# For example: NDS_GCOV_PATH := $(COMPILER_ROOT)/lib/gcc/$(COMPILER_PREFIX)/4.2.0
NDS_GCOV_PATH := $(COMPILER_ROOT)/lib/gcc/$(COMPILER_PREFIX)/<version>
##############################################################################
# OPTIONAL VARIABLES
# The following variables may or may not be necessary for the platform
# Please, only uncomment and update the relevant variables.
##############################################################################

# NDS helper libraries:
# PLATFORM_HELPER_LIBS and PLATFORM_SHARED_LIBS are not supported any more and should be removed
# NDS helper libraries are now being built from sources by the generic build system 


# Manufacturer helper libraries:
# List of all the helper libraries embedded in the platform delivery which MUST be linked DYNAMICALLY
# If there are several libraries for a specific functionality, they should be specified with a space between them
# For example: PLATFORM_XEGL_SHARED_LIBS:= cdiopengl v3ddriver
# PLATFORM_XPOWER_SHARED_LIBS := 
# PLATFORM_XUSB_TUNER_SHARED_LIBS :=
# PLATFORM_XWIFI_SHARED_LIBS := 
# PLATFORM_XMOCA_SHARED_LIBS := 
# PLATFORM_XDVBCI_SHARED_LIBS :=
# PLATFORM_XEGL_SHARED_LIBS :=  
# PLATFORM_NGI_COMMON_SHARED_LIBS := 
# PLATFORM_DAL_SHARED_LIBS := 


# NDS_KERNEL_CONFIG is the default config file to use to prepare the kernel sources. 
# It is necessary only if the tarball containing the Linux Kernel does not contain a .config file
# For example: NDS_KERNEL_CONFIG:=$(VOB_ROOT)/FUSIONOS_INPUT_DEL_4/DEL_FUSION_PACE865_BCM7335_LNUX_01/build_platform/buildsys/C252/configs/config.linux-pace_TDS866NSDX-initramfs
# NDS_KERNEL_CONFIG := $(VOB_ROOT)/$(NDS_FUSIONOS_PRE)_INPUT_DEL$(NDS_FUSIONOS_VER)/DEL_$(NDS_PLATFORM)/build_platform/


# PLATFORM_KERNEL_TARBALL is the name of the Linux Kernel tarball to untar if different from Linux_Kernel.tar.gz
# The system will then automatically untar: 
# 	$(PLATFORM_KERNEL_TARBALL).tar.gz 
# 	or $(PLATFORM_KERNEL_TARBALL)-$(NDS_SPK_VARIANT).tar.gz if $(NDS_SPK_VARIANT) is set on the make command line
# PLATFORM_KERNEL_TARBALL:=


# NDS_OPROF_PATH := 

##############################################################################
# Export list of all the variables defined above
##############################################################################

export PLATFORM_ROOT:=$(PLATFORM_ROOT)
export JAVA_HOME:=$(JAVA_HOME)
export COMPILER_ROOT:=$(COMPILER_ROOT)
export NDS_GCOV_PATH:=$(NDS_GCOV_PATH)
export PLATFORM_LIB_PREFIX:=$(PLATFORM_LIB_PREFIX)
export PLATFORM_LIB_SUFFIX:=$(PLATFORM_LIB_SUFFIX)
export PLATFORM_LIB_DYN_SUFFIX:=$(PLATFORM_LIB_DYN_SUFFIX)
export NDS_PLATFORM_ENDIAN:=$(NDS_PLATFORM_ENDIAN)
export ARCH:=$(ARCH)
export COMPILER_PREFIX:=$(COMPILER_PREFIX)

export PLATFORM_XPOWER_SHARED_LIBS:=$(PLATFORM_XPOWER_SHARED_LIBS)
export PLATFORM_XUSB_TUNER_SHARED_LIBS:=$(PLATFORM_XUSB_TUNER_SHARED_LIBS)
export PLATFORM_XWIFI_SHARED_LIBS:=$(PLATFORM_XWIFI_SHARED_LIBS)
export PLATFORM_XMOCA_SHARED_LIBS:=$(PLATFORM_XMOCA_SHARED_LIBS)
export PLATFORM_XDVBCI_SHARED_LIBS:=$(PLATFORM_XDVBCI_SHARED_LIBS)
export PLATFORM_XEGL_SHARED_LIBS:=$(PLATFORM_XEGL_SHARED_LIBS)
export PLATFORM_NGI_COMMON_SHARED_LIBS:=$(PLATFORM_NGI_COMMON_SHARED_LIBS)
export PLATFORM_DAL_SHARED_LIBS:=$(PLATFORM_DAL_SHARED_LIBS)
export NDS_KERNEL_CONFIG:=$(NDS_KERNEL_CONFIG)
export PLATFORM_KERNEL_TARBALL:=$(PLATFORM_KERNEL_TARBALL)
export NDS_OPROF_PATH:=$(NDS_OPROF_PATH)

#############################
# End of file.              #
#############################
