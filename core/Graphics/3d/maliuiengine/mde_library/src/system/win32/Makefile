#Magic to find the right directory to build from
ifndef FIND_BUILD_DIR_MAGIC
FIND_BUILD_DIR_MAGIC := 1
ifeq ($(wildcard topleveldir),)
.PHONY: $(MAKECMDGOALS) recurse_to_parent_and_build
$(MAKECMDGOALS): recurse_to_parent_and_build
recurse_to_parent_and_build:
	$(MAKE) -C .. $(MAKECMDGOALS)
endif
endif

WIN32_DIR ?= .

WIN32_SRCS := \
	$(WIN32_DIR)/win32_context.cpp \
	$(WIN32_DIR)/win32_input_devices.cpp \
	$(WIN32_DIR)/win32_system.cpp \
	$(WIN32_DIR)/win32_timer.cpp 


DEP_SRCS += $(WIN32_SRCS)

MDE_SRCS += $(WIN32_SRCS)

