
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

CLOUDLOGGER_COMPONENT=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_cloudlogger)/code/Server
BUILD_DIR ?= $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_cloudlogger)/code/Server

all:: $(BUILD_DIR)/CMakeCache.txt
	echo $(PWD)
	$(MAKE) VERBOSE=1 -C $(BUILD_DIR) -j4

$(BUILD_DIR)/CMakeCache.txt: $(CLOUDLOGGER_COMPONENT)/CMakeLists.txt
	echo $(CLOUDLOGGER_COMPONENT)
	/router/bin/cmake -B $(BUILD_DIR) -DCMAKE_TOOLCHAIN_FILE=$(PLATFORM_ROOT)/platform.cmake -DCMAKE_PREFIX_PATH=$(OSS_STAGING_DIR)/NDS -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -S $(CLOUDLOGGER_COMPONENT)
