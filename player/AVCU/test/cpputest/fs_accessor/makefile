#Set this to @ to keep the makefile quiet
SILENCE = @

MODULE_ROOT=../../..

include ../common_header.mk

#---- Outputs ----#
COMPONENT_NAME = fs_accessor_micro_test

#*********************************************************
# Compiler defines for this component
#*********************************************************

MODULE_ROOT=../../..

# --- SRC_FILES ---
# Use SRC_FILES to specifiy individual production
# code files.
# These files are compiled and put into the
# ProductionCode library and links with the test runner
SRC_FILES = \
	${MODULE_ROOT}/src/server/abr_wrapper/src/abr_wrapper_cache_file_system_accessor_impl.cpp \
	${MODULE_ROOT}/src/server/mor/src/avcu_mem.c

#example-src/Example.c

# --- SRC_DIRS ---
# Use SRC_DIRS to specifiy production directories
# code files.
# These files are compiled and put into a the
# ProductionCode library and links with the test runner
SRC_DIRS = \
	../fff \
	../fakes \

# --- TEST_SRC_FILES ---
# TEST_SRC_FILES specifies individual test files to build.  Test
# files are always included in the build and they
# pull in production code from the library
TEST_SRC_FILES = \
  ${MODULE_ROOT}/test/cpputest/cpputest_runner.cpp \
  ${MODULE_ROOT}/test/cpputest/fs_accessor/tests/cpputest_CacheFileSystemAccessor.cpp \

# --- TEST_SRC_DIRS ---
# Like TEST_SRC_FILES, but biulds everyting in the directory
TEST_SRC_DIRS = \
  ../fakes \
  ../fff \

# --- MOCKS_SRC_DIRS ---
# MOCKS_SRC_DIRS specifies a directories where you can put your
# mocks, stubs and fakes.  You can also just put them
# in TEST_SRC_DIRS
MOCKS_SRC_DIRS = \

# Turn on CppUMock
CPPUTEST_USE_EXTENSIONS = Y
INCLUDE_DIRS =\
  $(CPPUTEST_HOME)/include/ \
  ${MODULE_ROOT}/inc \
  ${MODULE_ROOT}/src/common/ \
  ${MODULE_ROOT}/src/server/inc \
  ${MODULE_ROOT}/src/server/abr_wrapper/inc \
  ${MODULE_ROOT}/src/server/abr_wrapper/src/inc \
  ${MODULE_ROOT}/../ciscosafec/include \
  ${MODULE_ROOT}/../build_system/components/api_4_0/inc \
  ${MODULE_ROOT}/../build_system/components/xtv/include \
  ${MODULE_ROOT}/../build_system/components/xtv/xtvser/inc \
  ${MODULE_ROOT}/../build_system/components/cmcf_evolution/inc \
  ${MODULE_ROOT}/../build_system/components/abr/inc \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/CDI_INC/include \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc \
  ../fff \
  ../fakes \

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

LD_LIBRARIES += -lpthread

# Turn off memory leak detection as I can't get placement new to compile
# with it enabled (even following the instructions in the manual :) )
CPPUTEST_USE_MEM_LEAK_DETECTION=N

# Uncomment for debug prints
#CPPUTEST_CPPFLAGS += -DDIAG_USE_PRINTF -DDIAG_DEBUG

CPPUTEST_CPPFLAGS += -std=c99

include ../common_footer.mk
