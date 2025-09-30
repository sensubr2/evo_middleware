#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the files 'process.mk' and
#                  'library.mk'.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                        library names.
##############################################################################

GLOBAL_PREBUILT_OBJECTS:=$(PROJECT_PREBUILT_LIBRARIES)
GLOBAL_PREBUILT_OBJECTS+=$(COMPONENT_PREBUILT_OBJECTS)

LIBRARIES_SOURCE_LIBRARIES:=$(filter-out $(GLOBAL_PREBUILT_OBJECTS),$(COMPONENT_SOURCE_LIBRARIES))

LIBRARIES_PREBUILT_LIBRARIES:=$(filter $(COMPONENT_SOURCE_LIBRARIES),$(GLOBAL_PREBUILT_OBJECTS))

ifneq (,$(strip $(LIBRARIES_PREBUILT_LIBRARIES)))
  LIBRARIES_PREBUILT_LIBRARIES_ABS := $(filter /%,$(LIBRARIES_PREBUILT_LIBRARIES))
  LIBRARIES_PREBUILT_LIBRARIES_REL := $(filter-out $(LIBRARIES_PREBUILT_LIBRARIES_ABS),$(LIBRARIES_PREBUILT_LIBRARIES))
endif

DAI_TARGET=install

.PHONY: all
ifndef __PARALLEL_BUILD__
all:: $(LIBRARIES_SOURCE_LIBRARIES)
else
all::
endif

include $(DAI_BUILD_SYSTEM_DIR)/libraries_path.mk

.PHONY: $(LIBRARIES_SOURCE_LIBRARIES)

#
# Make all the sublibraries
#
$(LIBRARIES_SOURCE_LIBRARIES):
	@if [ -n "$(OVERRIDE_LIBRARIES_DIR_$@)" ];\
	then\
		echo "    *** OVERRIDEN Target Library = $@ ***";\
	else\
		echo "    *** Target Library = $@ ***";\
	fi
	@if [ -z "$(LIBRARIES_DIR_$@)" ];\
	then\
		echo "ERROR LIBRARIES_DIR_$@ is not defined";\
		exit 1;\
	fi
	$(MAKE) --directory=$(DAI_ROOT)/$(LIBRARIES_DIR_$@) $(DAI_TARGET)
