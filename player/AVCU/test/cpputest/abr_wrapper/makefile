#Set this to @ to keep the makefile quiet
SILENCE = @

MODULE_ROOT=../../..

include ../common_header.mk

#---- Outputs ----#
COMPONENT_NAME = abr_wrapper_micro_test

#*********************************************************
# Compiler defines for this component
#*********************************************************

MODULE_ROOT=../../..


include ${MODULE_ROOT}/src/server/ffmpeg_base_config.mk

# --- SRC_FILES ---
# Use SRC_FILES to specifiy individual production
# code files.
# These files are compiled and put into the
# ProductionCode library and links with the test runner
SRC_FILES = \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_circular_buffer.cpp \
	${MODULE_ROOT}/src/erver/abr_wrapper/src/abr_wrapper_http_request_scheduler.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_playback_controller.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_stream_selector.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_session.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_http_manager.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_dm.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_worker_controller.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_pre_processor.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_cache_manager.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_throttler.cpp \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_utils.cpp \
	${MODULE_ROOT}/src/server/mor/src/avcu_mem.c \

#example-src/Example.c

# --- SRC_DIRS ---
# Use SRC_DIRS to specifiy production directories
# code files.
# These files are compiled and put into a the
# ProductionCode library and links with the test runner
SRC_DIRS = \

# --- TEST_SRC_FILES ---
# TEST_SRC_FILES specifies individual test files to build.  Test
# files are always included in the build and they
# pull in production code from the library
TEST_SRC_FILES = \
	tests/cpputest_runner.cpp \
	tests/cpputest_CacheManager.cpp \
	tests/cpputest_CircularBuffer.cpp \
	tests/cpputest_HttpRequestScheduler.cpp \
	tests/cpputest_PreProcessor.cpp \
	tests/cpputest_StreamSelector.cpp \
	tests/cpputest_WorkerController.cpp \
	tests/cpputest_Session.cpp \
	tests/cpputest_PlaybackController.cpp \
	tests/cpputest_DataManager.cpp \
	tests/cpputest_HttpManager.cpp \

# --- TEST_SRC_DIRS ---
# Like TEST_SRC_FILES, but biulds everyting in the directory
TEST_SRC_DIRS = \
	../fff \
	fakes \
	../fakes \
	adapters \
	../adapters \
	mocks \
	exploding_fakes \

# --- MOCKS_SRC_DIRS ---
# MOCKS_SRC_DIRS specifies a directories where you can put your
# mocks, stubs and fakes.  You can also just put them
# in TEST_SRC_DIRS
MOCKS_SRC_DIRS = \

# Turn on CppUMock
CPPUTEST_USE_EXTENSIONS = Y
INCLUDE_DIRS =\
	. \
	$(CPPUTEST_HOME)/include/ \
	$(CPPUTEST_HOME)/include/Platforms/Gcc \
	${MODULE_ROOT}/inc \
	${MODULE_ROOT}/src/server/inc \
	${MODULE_ROOT}/src/server/inc/cdm \
	${MODULE_ROOT}/src/server \
	${MODULE_ROOT}/src/common/inc \
	${MODULE_ROOT}/src/common/ \
	${MODULE_ROOT}/src/common/cdm \
	${MODULE_ROOT}/src/server/abr_wrapper/inc \
	${MODULE_ROOT}/src/server/abr_wrapper/src/inc \
	${MODULE_ROOT}/src/server/abr_wrapper/src \
	${MODULE_ROOT}/src/server/ffmpeg-0.11.1/libavutil/ \
	${MODULE_ROOT}/src/server/ffmpeg-0.11.1/libavformat \
	${MODULE_ROOT}/src/server/ffmpeg-0.11.1/libavcodec \
	${MODULE_ROOT}/src/server/ffmpeg-0.11.1/ \
	${MODULE_ROOT}/../build_system/components/logging_client/ \
	${MODULE_ROOT}/../build_system/components/xtv/include \
	${MODULE_ROOT}/../build_system/components/abr/inc \
	${MODULE_ROOT}/../build_system/components/hdi4/INC \
	${MODULE_ROOT}/../build_system/components/api_4_0/inc \
	${MODULE_ROOT}/../build_system/components/core_4_0/include \
	${MODULE_ROOT}/../build_system/components/xtv/include \
	${MODULE_ROOT}/../build_system/components/xtv/xtvser/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/mor/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/wrappers \
	${MODULE_ROOT}/../build_system/components/cmcf_evolution/inc \
	${MODULE_ROOT}/../build_system/components/VGV/inc \
	${MODULE_ROOT}/../build_system/components/VGV/include \
	${MODULE_ROOT}/../build_system/components/MHC_SSL/openssl/include/openssl \
	${MODULE_ROOT}/../build_system/components/abr/inc \
	${MODULE_ROOT}/../build_system/components/ssl_api/inc \
	${MODULE_ROOT}/../build_system/components/DRMA/include/ \
	${MODULE_ROOT}/../build_system/components/ucos_wrap/inc \
	${MODULE_ROOT}/../build_system/components/interactiveheaders \
	${MODULE_ROOT}/../build_system/components/xtv/include \
	${MODULE_ROOT}/../build_system/components/CDI/include \
	${MODULE_ROOT}/../build_system/components/ipc_fw/ipc/inc \
	${MODULE_ROOT}/../build_system/components/mhc_http_wrapper/inc \
	${MODULE_ROOT}/../build_system/components/MHC_SSL/openssl/include \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/wrappers \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/av_parser/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/ffmpeg-0.11.1 \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/ffmpeg-0.11.1/libavformat \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/ffmpeg-0.11.1/libavcodec \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/ffmpeg-0.11.1/libavutil \
	${MODULE_ROOT}/../build_system/components/AVCU/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/common \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/common/cdm \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/wvcdm/include \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/inc/cdm \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/abr_wrapper/inc \
	${MODULE_ROOT}/../build_system/components/AVCU/src/server/abr_wrapper/src/inc \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/CDI_INC/include \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/compiler/i686_nptl_gcc_x86_linux_01/nds/inc \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/nds \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/systemd \
	${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/FOS_INC/nds \
	${MODULE_ROOT}/../build_system/components/ciscosafec/include \
	${MODULE_ROOT}/.. \
	../fff \
	fakes \
	../fakes \
	adapters \
	../adapters \
	mocks \
	../exploding_fakes \


# --- CPPUTEST_OBJS_DIR ---
# if you have to use "../" to get to your source path
# the makefile will put the .o and .d files in surprising
# places.
# To make up for each level of "../", add place holder
# sub directories in CPPUTEST_OBJS_DIR
# each "../".  It is kind of a kludge, but it causes the
# .o and .d files to be put under objs.
# e.g. if you have "../../src", set to "test-objs/1/2"
# This is set no "../" in the source path.
CPPUTEST_OBJS_DIR = test-obj/1/2

CPPUTEST_USE_GCOV = Y
CPPUTEST_USE_VPATH = Y

CPPUTEST_LIB_DIR = test-lib
CPPUTEST_WARNINGFLAGS += -Wall
CPPUTEST_WARNINGFLAGS += #-Werror
CPPUTEST_WARNINGFLAGS += -Wswitch-default
CPPUTEST_WARNINGFLAGS += -Wfatal-errors
CPPUTEST_CXXFLAGS = -DABR_HTTP_CLIENT_ASYNC_SUPPORT -DCACHE_FILE_SYSTEM_IMPL_H=\"CacheFileSystemAccessorImpl.hpp\" -DLINT_ERRORS_ONLY= -DLINT_RESTORE= -DCPPUTEST_USE_STD_CPP_LIB -DCDI -DFEATURE_VOD_DLD_SUPPORT -DENABLE_MPEG_DASH
CPPUTEST_CFLAGS = -std=c99 -DABR_HTTP_CLIENT_ASYNC_SUPPORT -DLINT_ERRORS_ONLY= -DLINT_RESTORE=
CPPUTEST_CPPFLAGS += -DCDI_IOCTL_DEFINITIONS=\"../fakes/ioctl_magic.h\" -DENABLE_LP64_SUPPORT -DFEATURE_DASH_WIDEVINE_DRM
# Turn off memory leak detection as I can't get placement new to compile
# with it enabled (even following the instructions in the manual :) )
CPPUTEST_USE_MEM_LEAK_DETECTION=N
# Uncomment for debug prints
CPPUTEST_CPPFLAGS += -DDIAG_USE_PRINTF -DDIAG_DEBUG
CPPUTEST_CFLAGS += -Wno-documentation -Wno-documentation-unknown-command -Wno-documentation-pedantic -Wno-missing-prototypes 
CPPUTEST_CXXFLAGS += -Wno-documentation -Wno-documentation-unknown-command -Wno-documentation-pedantic -Wno-missing-variable-declarations -Wno-c++98-compat-pedantic 
CPPUTEST_CXXFLAGS += $(CPPUTEST_PLATFORM_CXXFLAGS)
# --- LD_LIBRARIES -- Additional needed libraries can be added here.
# commented out example specifies math library
#LD_LIBRARIES += -lm
# lrt needed for semaphores
LD_LIBRARIES += -lpthread

include ../common_footer.mk
