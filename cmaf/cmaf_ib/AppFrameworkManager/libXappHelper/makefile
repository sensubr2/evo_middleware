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
#  Version      :
#  Type of file :  makefile
#  Description  :  builder of libXappHelper library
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENT_NAME := libXappHelper

COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_libXappHelper)

LOCAL_PLATFORM_LIB_DYN_FLAGS :=
LOCAL_PLATFORM_LIB_DYN_FLAGS += -Wl,-whole-archive $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_cmaf_ib)/AppFrameworkManager/libXappHelper/liblibXappHelper.a -Wl,-no-whole-archive

all:: generate_dbus_proxy install

generate_dbus_proxy: $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_libXappHelper)/include/NABDBusProxy.h

$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_libXappHelper)/include/NABDBusProxy.h: $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_NAB)/code/dbus/nab.xml
	@echo "Generating header & source files from nab.xml for NAB D-BUS Proxy using libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --proxy=$@

install:
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmaf_ib)/AppFrameworkManager/libXappHelper/src	$(MAKE_ARGS)
	$(LOCAL_PLATFORM_CC) -shared -o $(NDS_BUILD_ROOT)/components/$(LIBRARIES_OUTDIR_libXappHelper)/libxapp_helper.so $(LOCAL_PLATFORM_LIB_DYN_FLAGS)

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


