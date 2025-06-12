#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for Fusion 2 project.
##############################################################################

include $(NDS_ROOT)/projects/fusion2/build_options.mk
include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

ifneq (,$(wildcard $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk))
  include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
else
  LOCAL_MSG:=Unable to find $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
  $(call WARNING,LOCAL_MSG)
  include $(NDS_TOOLS_ROOT)/platforms/$(NDS_PLATFORM)/setenv.mk
endif


SCRIPT_ARGS=

ifneq (, $(NDS_KW_PROFILE))
	SCRIPT_ARGS+= -k 
endif

ifeq ($(NDS_GCOV_abr), YES)
	GCOV_INVOKED="yes"
else
	GCOV_INVOKED="no"
endif


ABR_BUILD_DIR=$(NDS_ROOT)/..
export ABR_DIR=$(ABR_BUILD_DIR)
ABR_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE)/components/common_middleware/abr

RUN_TESTS_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)

ifneq (, $(filter BigEndian, $(NDS_PLATFORM_ENDIAN)))
export ENDIAN=BIG
TARGET=mips
else
export ENDIAN=LITTLE
TARGET=mipsel
endif

#export AR_FLAGS=$(LOCAL_PLATFORM_AR_FLAGS)

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
ifeq ($(NDS_USE_PARALLEL_BUILD),YES)
PARALLELISM=-j$(NDS_PARALLEL)
else
PARALLELISM=-j1
endif
else
PARALLELISM=-j1
endif

GCOV_BUILD_OPTS=-DNDEBUG
GCOV_BUILD_OPTS_LIB=-O3 --coverage

VOBS_DIR=$(NDS_ROOT)/../../..
MIPS_BIN=$(VOBS_DIR)/SYSTEM_BIN/mips4k_gcc_x86_linux_03/bin

CURL_PATH=$(NDS_BUILD_ROOT)/libcurl/output
LIBCURL_BUILD_DIR=$(NDS_BUILD_ROOT)/libcurl

ZLIB_SRC_DIR=$(VOBS_DIR)/CMS_SYSTEM_INFRASTRUCTURE/ZLIB
export ZLIB_DIR=$(NDS_BUILD_ROOT)/zlib
ZLIB_PATH=$(ZLIB_DIR)/src

TOOLCHAIN=$(COMPILER_PREFIX)
# Hardcoded to Pace product box for now
KERNEL_IMAGE=$(VOBS_DIR)/FUSIONOS_OUTPUT_DEL_4/KERN_FUSION_PACE865_BCM7335_LNUX_01/LittleEndian/release/BootImage/vmlinuz

export CC  := $(TOOLCHAIN)-gcc
export CXX := $(TOOLCHAIN)-g++
export AR  := $(TOOLCHAIN)-ar

#export PATH=$(PATH):$(MIPS_BIN)

$(CURL_PATH)/lib/libcurl.a: 
	@echo "Copying $(LIBCURL_DIR) to $(NDS_BUILD_ROOT)"
	mkdir -p  $(LIBCURL_BUILD_DIR); cp -af $(LIBCURL_DIR) $(NDS_BUILD_ROOT)
	@echo "Building libcurl" 
	cd $(LIBCURL_BUILD_DIR); \
	chmod a+w src/hugehelp.c; \
	./configure \
	--host=$(TOOLCHAIN) \
	--prefix=$(CURL_PATH) && \
	make $(PARALLELISM) CXX=g++ && \
	make install

$(ZLIB_PATH)/zlib.a: 
	@echo "Copying $(ZLIB_SRC_DIR) to $(NDS_BUILD_ROOT)"
	mkdir -p $(ZLIB_DIR)
	cp -arf $(ZLIB_SRC_DIR)/* $(ZLIB_DIR)
	@echo "Building zlib"
	cd $(ZLIB_DIR)/src; \
	cat src.mk > build.mk; \
	echo "COMPONENT_C_FILES:=\$$(filter-out zlib_version.c, \$$(COMPONENT_C_FILES))" >> build.mk; \
	echo "OBJS = \$$(COMPONENT_C_FILES:.c=.o)" >> build.mk; \
	echo "INCLUDES=-I../inc -Iinc -Iminizip -I$(VOBS_DIR)/COMMON_MIDDLEWARE/ABR/test/Mocks/Vgcdrm" >> build.mk; \
	echo "zlib.a: \$$(OBJS)" >> build.mk; \
	echo -e "\t$(TOOLCHAIN)-ar rcs zlib.a \$$(OBJS)" >> build.mk; \
	echo "%.o: %.c" >> build.mk; \
	echo -e "\t$(TOOLCHAIN)-gcc \$$(CFLAGS) \$$(INCLUDES) -c \$$*.c -o \$$*.o" >> build.mk; \
	make $(PARALLELISM) -f build.mk

$(ABR_OUTPUT_DIR)/build/build.opts:
	mkdir -p $(ABR_OUTPUT_DIR)/build
	cp -arf $(NDS_ROOT)/build.opts $(ABR_OUTPUT_DIR)/build/build.opts
	echo "modifying build.opts to build for test"; \
	sed -i 's/\(CFLAG_BUILD_OPTS ?=\)/\1 -DMS_SMOOTH_STREAMING_ABR_TEST_CODE_ONLY/' $@; \
	if [ "$(GCOV_INVOKED)" == "yes" ] ; then\
		echo "modifying build.opts to build with GCOV"; \
		sed -i '/CFLAG_LD_OPTS /s/$$/ -lgcov/g' $@; \
		sed -i 's/\(CFLAG_BUILD_OPTS ?=\)/\1 $(GCOV_BUILD_OPTS)/' $@; \
		sed -i 's/\(CFLAG_BUILD_OPTS_LIB ?=\)/\1 $(GCOV_BUILD_OPTS_LIB)/' $@; \
	fi	

SRC_DIRS = src src/SSPK_Wrapper 
TEST_DIRS = test/HttpClient/src test/Mocks/Vgcdrm test/UnitTests test/ComponentTests test/MockTests

COMMON_MAKE_OPTS = -f build.mk TARGET=mips MIPSBITS=$(VOBS_DIR)/SYSTEM_BIN CURL_PATH=$(CURL_PATH) ZLIB_PATH=$(ZLIB_PATH) TOOLCHAIN=$(TOOLCHAIN) BUILD_OPTS=$(ABR_OUTPUT_DIR)/build/build.opts VGCDRM_DIR=$(ABR_BUILD_DIR)/test/Mocks/Vgcdrm SYSTEMCOMMON_DIR=$(ABR_BUILD_DIR)/test/Mocks/Vgcdrm

src:
	mkdir -p $(ABR_OUTPUT_DIR)/$@
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@  $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/$@
	ln -fs $(ABR_BUILD_DIR)/$@/*.cpp $(ABR_OUTPUT_DIR)/$@

src/SSPK_Wrapper:
	mkdir -p $(ABR_OUTPUT_DIR)/src/$(@F)
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/src/SSPK_Wrapper
	ln -fs $(ABR_BUILD_DIR)/$@/src/*.cpp $(ABR_OUTPUT_DIR)/src/SSPK_Wrapper/src

test/ComponentTests:
	mkdir -p $(ABR_OUTPUT_DIR)/test/$(@F)/Frameworks
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/test/$(@F) SSPK_DIR=$(ABR_BUILD_DIR)/src
	mkdir -p $(RUN_TESTS_DIR)/$(@F)
	cp -f $(ABR_OUTPUT_DIR)/test/$(@F)/ComponentTests $(RUN_TESTS_DIR)/ComponentTests 
	if [ -d $(ABR_BUILD_DIR)/$@/TestSource ]; then \
		cp -rfL $(ABR_BUILD_DIR)/$@/TestSource $(RUN_TESTS_DIR)/ComponentTests; \
	fi

test/UnitTests:
	mkdir -p $(ABR_OUTPUT_DIR)/test/$(@F)
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/test/$(@F) SSPK_DIR=$(ABR_BUILD_DIR)/src
	mkdir -p $(RUN_TESTS_DIR)/$(@F)
	cp -f $(ABR_OUTPUT_DIR)/test/$(@F)/UnitTests $(RUN_TESTS_DIR)/UnitTests 
	cp -f $(ABR_OUTPUT_DIR)/test/$(@F)/SystemCounterTests $(RUN_TESTS_DIR)/UnitTests
	cp -frL $(ABR_BUILD_DIR)/$@/TestData $(RUN_TESTS_DIR)/UnitTests 

test/Mocks/Vgcdrm:
	mkdir -p $(ABR_OUTPUT_DIR)/test/Mocks/Vgcdrm
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/test/Mocks/Vgcdrm

test/MockTests:
	mkdir -p $(ABR_OUTPUT_DIR)/test/$(@F)
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/test/$(@F)
	mkdir -p $(RUN_TESTS_DIR)/$(@F)
	cp -f $(ABR_OUTPUT_DIR)/test/$(@F)/MockTests $(RUN_TESTS_DIR)/MockTests

test/HttpClient/src:
	mkdir -p $(ABR_OUTPUT_DIR)/test/HttpClient/src
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/$@ $(COMMON_MAKE_OPTS) OBJ_DIR=$(ABR_OUTPUT_DIR)/test/HttpClient/src 

abr_test: $(ABR_OUTPUT_DIR)/build/build.opts $(CURL_PATH)/lib/libcurl.a $(ZLIB_PATH)/zlib.a $(SRC_DIRS) $(TEST_DIRS) 
	cp -f $(NDS_ROOT)/run_tests.sh $(RUN_TESTS_DIR)/component_startup.sh

.PHONY: $(ABR_OUTPUT_DIR)/build/build.opts $(SRC_DIRS) $(TEST_DIRS) abr_test

all:: abr_test

include $(NDS_ROOT)/projects/fusion2/makefile



