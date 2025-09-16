#Set this to @ to keep the makefile quiet
#SILENCE = @

MODULE_ROOT=../../..

include ../common_header.mk

#---- Outputs ----#
COMPONENT_NAME = abr_vod_download_micro_test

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
  ${MODULE_ROOT}/../data_provider/db/pvr/src/pvr_schema.c \
  ${MODULE_ROOT}/msp_core/src/cabrvoddldsession_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cdownloadsession_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessioneventmgr_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionmgr_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionview_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cmsphelper_dp.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionalarmmgr.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessioncontext.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionnwmonitor.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionfactory.cpp \
  ${MODULE_ROOT}/msp_core/src/mspif.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionscheduler.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionviewmgr.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessioncontextmgr.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessionnotificationmgr.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasession.cpp \
  ${MODULE_ROOT}/msp_core/src/cnotifyclient.cpp \
  ${MODULE_ROOT}/msp_core/src/cmediasessioncahelper.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/cmutex.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/clist.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/list.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/clock.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/ctime.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/cobject.cpp \
  ${MODULE_ROOT}/../common_utils/comn_util/src/cloggedobject.cpp \


# --- SRC_DIRS ---
# Use SRC_DIRS to specifiy production directories
# code files.
# These files are compiled and put into a the
# ProductionCode library and links with the test runner
SRC_DIRS = 

# --- TEST_SRC_FILES ---
# TEST_SRC_FILES specifies individual test files to build.  Test
# files are always included in the build and they
# pull in production code from the library
TEST_SRC_FILES = \
  ../cpputest_runner.cpp \

# --- TEST_SRC_DIRS ---
# Like TEST_SRC_FILES, but biulds everyting in the directory
TEST_SRC_DIRS = \
  tests \


# --- MOCKS_SRC_DIRS ---
# MOCKS_SRC_DIRS specifies a directories where you can put your
# mocks, stubs and fakes.  You can also just put them
# in TEST_SRC_DIRS
MOCKS_SRC_DIRS = \
  ./exploding_fakes \
  ./../mocks \

# Turn on CppUMock
CPPUTEST_USE_EXTENSIONS = Y
INCLUDE_DIRS =\
  . \
  ../exploding_fakes \
  ../fakes \
  $(CPPUTEST_HOME)/include/ \
  $(CPPUTEST_HOME)/include/Platforms/Gcc \
  ${MODULE_ROOT}/Test/cpputest/fakes \
  ${MODULE_ROOT}/msp_core/inc \
  ${MODULE_ROOT}/../core_4_0/include \
  ${MODULE_ROOT}/../uplayer/include \
  ${MODULE_ROOT}/../xcatalog/export \
  ${MODULE_ROOT}/../xcatalog/export/mor \
  ${MODULE_ROOT}/../xpsched/export \
  ${MODULE_ROOT}/../XTAG/export \
  ${MODULE_ROOT}/../deviceman/export \
  ${MODULE_ROOT}/../xsetup/export \
  ${MODULE_ROOT}/../impexp/export \
  ${MODULE_ROOT}/../xpvr/export \
  ${MODULE_ROOT}/../ctm/export \
  ${MODULE_ROOT}/../xdebug/export \
  ${MODULE_ROOT}/../xclient/export \
  ${MODULE_ROOT}/../xinit/export \
  ${MODULE_ROOT}/../xutils_high/export \
  ${MODULE_ROOT}/../rcm/export \
  ${MODULE_ROOT}/../AVCU/inc \
  ${MODULE_ROOT}/../cmcf_evolution/inc \
  ${MODULE_ROOT}/../data_provider/db/pvr/inc \
  ${MODULE_ROOT}/../data_provider/inc \
  ${MODULE_ROOT}/../data_provider/db/inc \
  ${MODULE_ROOT}/../data_provider/src/inc \
  ${MODULE_ROOT}/../data_provider/packer/native/pvr/inc \
  ${MODULE_ROOT}/../core_4_0/sqlite/inc \
  ${MODULE_ROOT}/../xutils/inc \
  ${MODULE_ROOT}/../xutils/export \
  ${MODULE_ROOT}/../xosglue/export \
  ${MODULE_ROOT}/../xinc \
  ${MODULE_ROOT}/../xtvfs/export \
  ${MODULE_ROOT}/../xpush/export \
  ${MODULE_ROOT}/../hdi4/INC \
  ${MODULE_ROOT}/../api_4_0/inc \
  ${MODULE_ROOT}/../casm/inc \
  ${MODULE_ROOT}/../nds_include/mor \
  ${MODULE_ROOT}/../common_utils/comn_util/inc \
  ${MODULE_ROOT}/../xpvr/inc \
  ${MODULE_ROOT}/../MH_VWS/src/platform/inc/ \
  ${MODULE_ROOT}/../MH_VWS/src/platform/evo/server/src/inc/ \
  ${MODULE_ROOT}/../MH_VWS/src/platform/evo/server/inc/ \
  ${MODULE_ROOT}/../MH_VWS/src/platform/common/inc/ \
  ${MODULE_ROOT}/../MH_VWS/inc/ \
  ${MODULE_ROOT}/../MH_VWS/src/core/nwm/inc/ \
  ${MODULE_ROOT}/../service_provider/inc/ \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/CDI_INC/include \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/compiler/i686_nptl_gcc_x86_linux_01/nds/inc \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/nds \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/systemd \
  ${MODULE_ROOT}/../BLD_VSTB_x86_LNUX_01/platform_cfg/linux/inc/FOS_INC/nds \
  ${MODULE_ROOT}/../common_utils/http_client/include \
  ${MODULE_ROOT}/../mhc_http_wrapper/inc \
  ${MODULE_ROOT}/../sam/SAM/export/ \
  ${MODULE_ROOT}/../abr/inc/ \
  ${MODULE_ROOT}/../ucos_wrap/inc/ \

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

CPPUTEST_USE_VPATH = Y

CPPUTEST_LIB_DIR = test-lib
CPPUTEST_WARNINGFLAGS += -Wall
CPPUTEST_WARNINGFLAGS += -Wswitch-default
CPPUTEST_WARNINGFLAGS += -Wfatal-errors

# Turn off memory leak detection as I can't get placement new to compile
# with it enabled (even following the instructions in the manual :) )
CPPUTEST_USE_MEM_LEAK_DETECTION=N

CPPUTEST_CPPFLAGS += -DMW_CORE \
                     -DFEATURE_VOD_DLD_SUPPORT \
                     -DENABLE_MPEG_DASH \
                     -DFEATURE_DRM_SUPPORT \
                     -DXTVSER_FEATURE_EMD_SUPPORT \
                     -DENABLE_TWO_STEP_INIT \
                     -Dvirtualmalloc=malloc \
                     -Dvirtualcalloc=calloc \
                     -Dvirtualrealloc=realloc \
                     -Dvirtualfree=free \
                     -DENABLE_EMD \
                     -DXTVSER_CONFIG_XTV_ROADMAP_7 \
                     -DXTVSER_CONFIG_PROJECT_NAME=MspCppUTests \
                     -DXTVSER_CONFIG_MW_NAME="NotDefined" \
                     -DXTVSER_CONFIG_PLATFORM_NAME \
                     -DXTVSER_CONFIG_CPU_NAME \
                     -DXTVSER_CONFIG_CPU_BIG_ENDIAN \
                     -DENABLE_LP64_SUPPORT \
                     -DLINT_ERRORS_ONLY= \
                     -DLINT_RESTORE= 

CPPUTEST_CXXFLAGS += $(CPPUTEST_PLATFORM_CXXFLAGS)

include ../common_footer.mk
