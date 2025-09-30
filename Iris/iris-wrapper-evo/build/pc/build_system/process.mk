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
#  File Name    :  process.mk
#  Type of file :  makefile
#  Description  :  Generic makefile to create processes.
#
###############################################################################


##################################################################
#
# Error checking for this makefile - what does it depend on,
# is that defined? If not, force an error!
#
##################################################################
CALL_FROM_PROCESS=YES

ifeq (,$(strip $(COMPONENT_NAME)))
  $(error ERROR: COMPONENT_NAME not defined.)
endif

##################################################################
#
# Bad practise to not define what you want to build, so if it
# hasn't been defined on the command line, assume "all" target
#
##################################################################

include $(DAI_BUILD_SYSTEM_DIR)/warning.mk
include $(DAI_BUILD_SYSTEM_DIR)/libraries.mk

PROCESS_OR_LIBRARY_OUTPUT_PATH := $(DAI_BUILD_ROOT)/components/$(COMPONENT_NAME)

##################################################################
#
# Includes needed by this makefile.
#
##################################################################
include $(DAI_BUILD_SYSTEM_DIR)/common.mk


##################################################################
#
# External Targets.
#
##################################################################

##################################################################
#
# Define the phony targets.
#
##################################################################
LOCAL_PROCESS_NAME:=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(COMPONENT_NAME)$(PLATFORM_EXE_SUFFIX)

.PHONY: all
all:: print_start create_output_repository $(LOCAL_PROCESS_NAME) print_end

print_start:
	echo Start:$(COMPONENT_NAME):`date +%s`

print_end:
	echo End:$(COMPONENT_NAME):`date +%s`

define LOCAL_PROCESS_STRIP_PROCESS
    @echo Removing debug information from $@
        $(PLATFORM_STRIP) $@
endef

define LOCAL_PROCESS_COPY_TO_FILESYSTEM
   @echo Copying $@ to file system
   $(COMMANDS_CP) $(CP_OPTIONS) $@ $(DAI_BUILD_ROOT)/$(notdir $@)
endef

$(LOCAL_PROCESS_NAME):: $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	$(PLATFORM_BUILD_PROCESS_FROM_OBJECTS)
	# move process binary to top level output directory. Ignore object and GCOV related files
	find $(PROCESS_OR_LIBRARY_OUTPUT_PATH) -not -iname "*.o" -not -name "*.gcno" -not -name "*.gcda" -type f -exec mv {} $(DAI_BUILD_ROOT) \;


