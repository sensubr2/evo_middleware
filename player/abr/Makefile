# Makefile for ABR
#
# make                        # (Builds for local machine)
#
# * MIPS targets:
#
# make TARGET=mips            # (Builds for little endian MIPS)
# make TARGET=mips ENDIAN=BIG # (Builds for big endian MIPS)
#
# MIPS builds expect to find cross compiler and libcurl in ~/MipsBits
#
# * SSL usage:
#
# To use SSL for Tester program pass the argument 'USE_SSL=yes' to ./docker-build.sh or 'make'
# Currently works only for intel 32 (all32 opts) and 64 bit (default opts)
#
# While switching between different word-size/TARGET_BIT do something like the following to clean
# existing ssl tree (otherwise older object files might get in the way). Use setup_all32_opts if your
# previous build was 32bit.
#
# ./docker-enter.sh "make setup_default_opts '\$openssl_clean' USE_SSL=yes"
#

DEBUG=-g
CFLAGS=-Wall -Werror -c $(DEBUG)
INCLUDES=-I../inc/ -I./inc
TARGET_BIT=
TARGET_BIT_BOOST=

# Uses default build.opts if not overridden
# different build configs use different build.opts files and this makefile gets called recursively with the new build.opts setting
BUILD_OPTS ?= build/build.opts
-include $(BUILD_OPTS)

# Default to little endian. Can be overriden on the command line
export ENDIAN ?= LITTLE

ifeq ($(TARGET),mips)
  export MIPSBITS ?= $(HOME)/MipsBits
  export ZLIB_DIR ?= $(MIPSBITS)/zlib
  export PATH ?= $(PATH):$(MIPSBITS)/mips4k_gcc_x86_linux_03/bin:$(MIPSBITS)/zlib/inc

  ifeq ($(ENDIAN),LITTLE)
    export CURL_PATH ?= $(MIPSBITS)/curl-7.22.0/output_el
    export ZLIB_PATH ?= $(ZLIB_DIR)/output_el
    export TOOLCHAIN ?= mipsel-linux-uclibc
  else
    export CURL_PATH ?= $(MIPSBITS)/curl-7.22.0/output
    export ZLIB_PATH ?= $(ZLIB_DIR)/output
    export TOOLCHAIN ?= mips-linux-uclibc
  endif

  export CC  := $(TOOLCHAIN)-gcc
  export CXX := $(TOOLCHAIN)-g++
  export AR  := $(TOOLCHAIN)-ar

  ifeq "$(wildcard $(MIPSBITS) )" ""
    $(warning "** Unable to find MIPS tools dir. Expecting it in $(MIPSBITS) **")
  endif
else
  ifeq (,$(CC))
    export CC=gcc
  endif
  ifeq (,$(CXX))
    export CXX=g++
  endif
  # local zlib dependency, instead of system zlib
  ifneq (,$(LIBS_OBJ_DIR))
    # zlib headers in $(ZLIB_DIR)/inc
    # zlib library in $(ZLIB_PATH)
    export ZLIB_DIR=$(LIBS_OBJ_DIR)/zlib
    export ZLIB_PATH=$(ZLIB_DIR)/lib
  endif
endif

# Jenkins CI has weird RHEL 5 gcc44 install, needs different lcov options
ifeq ("g++44","$(CXX)")
  LCOV=lcov --rc lcov_branch_coverage=1 --gcov-tool gcov44
  GENHTML=genhtml --branch-coverage --demangle-cpp
else
  ifeq (,$(LCOV))
    LCOV=lcov
  endif
  ifeq (,$(GENHTML))
    GENHTML=genhtml
  endif
endif

OBJS = $(SRCS:.cpp=.o)

SUBDIRS_CORE=src test/HttpClient/src
SRC_DEPENDS=
EXTRA_DEPENDS=
CURL_DEPENDS=$(TARGET_ZLIB)

# Sentinel files acting as freshness target, some are actual lib archives and some are
# marker files. This is needed for preventing depenedency chains that force
# unnecessary build when a real file target exists between two phony targets.
#
TARGET_ZLIB=$(LIBS_OBJ_DIR)/zlib/lib/libz.a
TARGET_CRYPTOPP=$(LIBS_OBJ_DIR)/cryptopp/lib/libcryptopp.a
TARGET_CURL=$(LIBS_OBJ_DIR)/curl/.curl_built
TARGET_SSL=$(LIBS_OBJ_DIR)/openssl/.openssl_built
TARGET_BOOST=$(LIBS_OBJ_DIR)/boost/.boost_built

# if this is NOT a no boost build then we need to trigger a boost build
# everything depends on boost if enabled
ifeq (,$(findstring -DABR_NO_BOOST,$(CFLAG_BUILD_OPTS)))
SRC_DEPENDS+= $(TARGET_BOOST)
EXTRA_DEPENDS+= $(TARGET_BOOST)
endif

ifneq (,$(findstring $(USE_SSL), yes y true))
CURL_SSL_OPTION=--with-ssl=$(LIBS_OBJ_DIR)/openssl/
CURL_DEPENDS+=$(TARGET_SSL)
  ifeq (-m32,$(TARGET_BIT))
    OPENSSL_OPTIONS=no-dso no-shared no-asm 386
    OPENSSL_TARGET=linux-generic32
  else
    OPENSSL_OPTIONS=no-dso no-shared
    OPENSSL_TARGET=linux-x86_64
  endif
endif

SUBDIRS=$(SUBDIRS_CORE) test/UnitTests test/ComponentTests/Adaptors test/ComponentTests test/Tester test/BRLimiterTestTool test/MockTests test/HttpClientTester tools/fuzzing/src test/NetworkBehaviourSim test/Mocks/Vgcdrm
OBJ_DIR ?= $(CURDIR)
# LIBS_OBJ_DIR is used for 3rd-party libraries that get built once and used in multiple configs,
# set to an invalid value so that it is obvious if you forget to set it
# eg if you didn't use one of the helper targets
LIBS_OBJ_DIR ?= invalid

DOXYGEN_DIR=src/doxygen

BUILDNAME=default

# Canned recipes

# Make a set of directories if they don't already exist
define createDir
  @echo Creating '$1'
  @mkdir -p '$1'
endef

# Initialise OBJ_DIR and BUILD_OPTS variables for a specific buildroot subdirectory
define setupBuildOpts
  @echo Creating '$1'
  $(eval OBJ_DIR=$(CURDIR)/buildroot/$1)
  export OBJ_DIR
  $(eval BUILD_OPTS=$(OBJ_DIR)/build.opts)
  export BUILD_OPTS
  $(call createDir,$(OBJ_DIR))
  $(eval LIBS_OBJ_DIR=$(CURDIR)/buildroot/$2)
  export LIBS_OBJ_DIR
  $(call createDir,$(LIBS_OBJ_DIR))
endef

# Print a nice message banner
define echoBanner
  @echo
  @echo =============================================
  @echo   $1
  @echo =============================================
  @echo
endef

define compileObj
  $(call createDir,$(OBJ_DIR)/$1)
  +$(MAKE) -C $1 --makefile=build.mk $2 OBJ_DIR=$(OBJ_DIR)/$1 LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) VGCDRM_DIR=$(CURDIR)/test/Mocks/Vgcdrm SYSTEMCOMMON_DIR=$(CURDIR)/test/Mocks/Vgcdrm
endef

# Executes test cases, exits on error or test failure
# Arguments Test dir, Test executable, XML results
define runTestCommand
  cd $1 && $2 --gtest_output=xml:$3 || ( R=$$?; echo Failed while running $2; exit $$R )
endef

# Executes test cases, exits on error but ignores test failures (assumes crashes, segfaults lead to exit code > 1)
# Arguments  Test dir, Test executable, XML results, Test logfile
define runTestCommandIgnoringTestFailures
  set -o pipefail; cd $1 && ( $2 --gtest_output=xml:$3 | tee $4 ) || ( R=$$?; if [ $$R -le 1 ]; then echo Ignoring test failure while running $2; else echo Failed while running $2; exit $$R; fi; )
endef

# Runs unit tests with binaries in buildroot and the test files in the test dir
define runUnitTests
  $(call runTestCommand,$(CURDIR)/test/UnitTests,$(OBJ_DIR)/test/UnitTests/UnitTests,$(OBJ_DIR)/test/UnitTests_$1.xml)
  $(call runTestCommand,$(CURDIR)/test/MockTests,$(OBJ_DIR)/test/MockTests/MockTests,$(OBJ_DIR)/test/MockTests_$1.xml)
  if [ -e $(OBJ_DIR)/test/UnitTests/SystemCounterTests ]; then $(call runTestCommand,$(CURDIR)/test/UnitTests,$(OBJ_DIR)/test/UnitTests/SystemCounterTests,$(OBJ_DIR)/test/SystemCounter_$1.xml); fi
endef

# Runs unit and component tests with binaries in buildroot and the test files in the test dir
define runAllTests
  $(call runUnitTests,$1)
  $(call runTestCommand,$(CURDIR)/test/ComponentTests,$(OBJ_DIR)/test/ComponentTests/ComponentTests,$(OBJ_DIR)/test/ComponentTests_$1.xml)
endef

# Runs component tests with binaries in buildroot and the test files in the test dir
define runComponentTests
  $(call runTestCommand,$(CURDIR)/test/ComponentTests,$(OBJ_DIR)/test/ComponentTests/ComponentTests,$(OBJ_DIR)/test/ComponentTests_$1.xml)
endef

# Runs unit tests with binaries in buildroot and the test files in the test dir
# CI version - test failures are ignored / shown on CI output
# Copies logs and xml files to target/staged-reports
define runUnitTestsCI
  mkdir -p $(CURDIR)/target/staged-reports
  -rm $(OBJ_DIR)/test/UnitTests_$1.xml $(OBJ_DIR)/test/MockTests_$1.xml $(OBJ_DIR)/test/SystemCounter_$1.xml
  $(call runTestCommandIgnoringTestFailures,$(CURDIR)/test/UnitTests,$(OBJ_DIR)/test/UnitTests/UnitTests,$(OBJ_DIR)/test/UnitTests_$1.xml,$(CURDIR)/target/staged-reports/UnitTests_$1.txt)
  $(call runTestCommandIgnoringTestFailures,$(CURDIR)/test/MockTests,$(OBJ_DIR)/test/MockTests/MockTests,$(OBJ_DIR)/test/MockTests_$1.xml,$(CURDIR)/target/staged-reports/MockTests_$1.txt)
  if [ -e $(OBJ_DIR)/test/UnitTests/SystemCounterTests ]; then $(call runTestCommandIgnoringTestFailures,$(CURDIR)/test/UnitTests,$(OBJ_DIR)/test/UnitTests/SystemCounterTests,$(OBJ_DIR)/test/SystemCounter_$1.xml,$(CURDIR)/target/staged-reports/SystemCounter_$1.txt); fi
  # Process results of tests
  if [ -e $(OBJ_DIR)/test/UnitTests_$1.xml ]; then \
    $(CURDIR)/utils/JenkinsScripts/convertGtestXml.sh $(OBJ_DIR)/test/UnitTests_$1.xml $(CURDIR)/target/staged-reports/UnitTests_$1.xml $1 UnitTests; \
  fi
  if [ -e $(OBJ_DIR)/test/MockTests_$1.xml ]; then \
    $(CURDIR)/utils/JenkinsScripts/convertGtestXml.sh $(OBJ_DIR)/test/MockTests_$1.xml $(CURDIR)/target/staged-reports/MockTests_$1.xml $1 MockTests; \
  fi
  if [ -e $(OBJ_DIR)/test/SystemCounter_$1.xml ]; then \
    $(CURDIR)/utils/JenkinsScripts/convertGtestXml.sh $(OBJ_DIR)/test/SystemCounter_$1.xml $(CURDIR)/target/staged-reports/SystemCounter_$1.xml $1 SystemCounter; \
  fi
endef

# Runs unit and component tests with binaries in buildroot and the test files in the test dir
# CI version - test failures are ignored / shown on CI output
# Copies logs and xml files to target/staged-reports
define runAllTestsCI
  mkdir -p $(CURDIR)/target/staged-reports
  -rm $(OBJ_DIR)/test/ComponentTests_$1.xml
  $(call runUnitTestsCI,$1)
  $(call runTestCommandIgnoringTestFailures,$(CURDIR)/test/ComponentTests,$(OBJ_DIR)/test/ComponentTests/ComponentTests,$(OBJ_DIR)/test/ComponentTests_$1.xml,$(CURDIR)/target/staged-reports/ComponentTests_$1.txt)
  if [ -e $(OBJ_DIR)/test/ComponentTests_$1.xml ]; then \
    $(CURDIR)/utils/JenkinsScripts/convertGtestXml.sh $(OBJ_DIR)/test/ComponentTests_$1.xml $(CURDIR)/target/staged-reports/ComponentTests_$1.xml $1 ComponentTests; \
  fi
endef

# Setup targets list
# Note that the name must match "setup_*_opts"

SETUP_TARGETS=setup_default_opts setup_all_opts setup_all32_opts setup_all_internal_drm_opts setup_release_opts setup_pcshow_opts setup_release_coverage_opts setup_fuzzing_opts

# Phony targets that should always be rebuilt
PHONY:= subdirs playerLibs build all clean $(SUBDIRS)
PHONY+= $(SETUP_TARGETS)
PHONY+= $(patsubst setup_%,build_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,test_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,alltest_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,clean_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,doxygen_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,testCI_%,$(SETUP_TARGETS))
PHONY+= $(patsubst setup_%,alltestCI_%,$(SETUP_TARGETS))
PHONY+= build_allbuilds test_allbuilds alltest_allbuilds clean_allbuilds
PHONY+= build_everything test_everything alltest_everything clean_everything
PHONY+= tests alltests testallbuilds releasealltests componenttests
PHONY+= initialise_report_release_coverage_opts generate_report_release_coverage_opts generatecoveragereport
PHONY+= mostlyclean internalclean
PHONY+= makedoxygen release cppcheck
PHONY+= prepareDefaultCI testDefaultCI prepareAllCI testAllCI coverageCI
PHONY+= $$Abr $$HttpClient $$VgcdrmMock $$UnitTestsCommon
PHONY+= $$cryptopp_clean $$curl_clean $$boost_clean $$zlib_clean $$openssl_clean $$UnitTests

.PHONY: $(PHONY)

# First target, this is run if you call 'make'
build: build_default_opts

# default clean handles default build
clean: clean_default_opts

# Libraries from libs tarball

$(LIBS_OBJ_DIR)/cryptopp/lib/libcryptopp.a:
	$(call createDir,$(LIBS_OBJ_DIR)/cryptopp)
	# Disables support for Intel AVX instructions
	# default makefile uses -march=native and Jenkins CI
	# tries to use instructions the assembler doesn't understand
	cd $(CURDIR)/libs/cryptopp/cryptopp563/cryptopp/ && \
	CXXFLAGS="$(CXXFLAGS) -DNDEBUG -g2 -O2 -mno-avx $(TARGET_BIT)" $(MAKE) static && \
	$(MAKE) PREFIX=$(LIBS_OBJ_DIR)/cryptopp install && \
	$(MAKE) clean

$$cryptopp_clean:
	rm -rf $(LIBS_OBJ_DIR)/cryptopp

$(TARGET_BOOST):
	# special handling for Centos 5 with GCC 4.4 (Jenkins CI)
	$(call createDir,$(LIBS_OBJ_DIR)/boost)
	cd $(CURDIR)/libs/boost/boost_1_50_0/ && \
	if [ "$(CXX)" = "g++44" ]; then \
	  ./bootstrap.sh --with-toolset=cc --with-libraries=thread,system,date_time && \
	  ./bootstrap.sh --with-toolset=gcc --with-bjam=bjam --with-libraries=thread,system,date_time && \
	  echo "using gcc : 4.4 : g++44 ;" > tools/build/v2/site-config.jam && \
	  ./b2 toolset=gcc-4.4 --with-thread --with-date_time link=static threading=multi $(TARGET_BIT_BOOST) --prefix=$(LIBS_OBJ_DIR)/boost install; \
	else \
	  ./bootstrap.sh --with-libraries=thread,system,date_time && \
	  ./b2 --with-thread --with-date_time link=static threading=multi $(TARGET_BIT_BOOST) --prefix=$(LIBS_OBJ_DIR)/boost install; \
	fi
	touch $(TARGET_BOOST)

$$boost_clean:
	rm -rf $(LIBS_OBJ_DIR)/boost

$(TARGET_CURL): $(CURL_DEPENDS)
	$(call createDir,$(LIBS_OBJ_DIR)/curl/stage)
	cd $(LIBS_OBJ_DIR)/curl/stage/ && \
	CFLAGS="$(TARGET_BIT)" $(CURDIR)/libs/curl/curl-7.47.1/configure --srcdir=$(CURDIR)/libs/curl/curl-7.47.1 \
	--config-cache --enable-shared=no --enable-static=yes \
	--disable-ftp --disable-file --disable-ldap --disable-ldaps \
	--disable-rtsp --disable-dict --disable-telnet --disable-tftp \
	--disable-pop3 --disable-imap --disable-smb --disable-smtp \
	--disable-gopher --disable-manual --disable-sspi \
	--disable-unix-sockets --disable-cookies \
	--without-libssh2 --without-librtmp \
	$(CURL_SSL_OPTION) \
	--with-zlib=$(ZLIB_DIR) \
	--host=$(TOOLCHAIN) \
	--prefix=$(LIBS_OBJ_DIR)/curl && \
	$(MAKE) && \
	$(MAKE) install && \
	touch $(TARGET_CURL)

$$curl_clean:
	rm -rf $(LIBS_OBJ_DIR)/curl

# Zlib - used by curl and emitting MPD to log (see build/build.opts)
$(TARGET_ZLIB):
	cd $(CURDIR)/libs/zlib/zlib-1.2.8/ && \
	CFLAGS="$(CFLAGS) $(TARGET_BIT) -fPIC" ./configure --static --prefix=$(LIBS_OBJ_DIR)/zlib && \
	$(MAKE) && \
	$(MAKE) install && \
	$(MAKE) clean
	# Curl expects zlib headers in default include folder, but SSPK makefiles look in inc
	cd $(LIBS_OBJ_DIR)/zlib/ && \
	ln -sf include inc

$$zlib_clean:
	rm -rf $(LIBS_OBJ_DIR)/zlib

# OpenSSL for standalone builds of Tester (and if it makes any sense, component and unit test processes).
$(TARGET_SSL):
	$(call createDir,$(LIBS_OBJ_DIR)/openssl/)
	@echo "OpenSSL build, CFLAGS=$(CFLAGS) $(TARGET_BIT)"
	cd $(CURDIR)/libs/openssl/openssl-1.0.1u/ && \
	$(MAKE) clean && \
	./Configure $(filter-out -c, $(CFLAGS)) --prefix=$(LIBS_OBJ_DIR)/openssl $(OPENSSL_OPTIONS) $(TARGET_BIT) $(OPENSSL_TARGET) && \
	$(MAKE) && \
	$(MAKE) install_sw && \
	touch $(TARGET_SSL)

# Currently openssl is only used by libcurl
$$openssl_clean: $$curl_clean
	rm -rf $(LIBS_OBJ_DIR)/openssl
	cd $(CURDIR)/libs/openssl/openssl-1.0.1u/ && make clean

# main code

$$HttpClient: $(EXTRA_DEPENDS) $(TARGET_CURL)
	$(call compileObj,test/HttpClient/src)

$$VgcdrmMock: $(EXTRA_DEPENDS)
	$(call compileObj,test/Mocks/Vgcdrm)

$$Abr: $(EXTRA_DEPENDS)
	$(call compileObj,src)

# tests

$$UnitTestsCommon: $$Abr $(SRC_DEPENDS) $$HttpClient $$VgcdrmMock
	$(call compileObj,test/UnitTests,UnitTestsCommon)

test/Tester: $$Abr $(SRC_DEPENDS) $$HttpClient $(TARGET_CRYPTOPP) $$VgcdrmMock
	$(call compileObj,$@)

test/BRLimiterTestTool: $$Abr $(SRC_DEPENDS) $$HttpClient $$VgcdrmMock
	$(call compileObj,$@)

test/HttpClientTester: $$Abr $(SRC_DEPENDS) $$HttpClient $$VgcdrmMock
	$(call compileObj,$@)

# gtest - each of these compiles gtest in their build scripts

test/UnitTests: $$Abr $(SRC_DEPENDS) $$UnitTestsCommon $$HttpClient $$VgcdrmMock
	$(call compileObj,$@)

test/MockTests: $$Abr $(SRC_DEPENDS) $$HttpClient $$VgcdrmMock
	$(call compileObj,$@)

test/ComponentTests/Adaptors: $$Abr $(SRC_DEPENDS)
	$(call compileObj,$@)

test/ComponentTests: $$Abr $(SRC_DEPENDS) $$HttpClient $(TARGET_CRYPTOPP) $$VgcdrmMock
	$(call compileObj,$@)

test/NetworkBehaviourSim: $$Abr $(SRC_DEPENDS) $$UnitTestsCommon
	$(call compileObj,$@)

tools/fuzzing/src: $$Abr $(SRC_DEPENDS) $$HttpClient
	$(call compileObj,$@)

subdirs: test/UnitTests test/MockTests test/ComponentTests/Adaptors test/ComponentTests test/Tester test/BRLimiterTestTool test/HttpClientTester test/NetworkBehaviourSim tools/fuzzing/src

playerLibs: $$Abr $(SRC_DEPENDS) $$HttpClient $(TARGET_CRYPTOPP)

# Setup targets
# These configure build.opts for each build flavour
# Note that the name must match "setup_*_opts"

setup_default_opts:
	$(call echoBanner,Initialising build with default build options)
	$(call setupBuildOpts,default_opts,libs)
	$(call echoBanner,$(CFLAG_BUILD_OPTS_LIB))
	cp build/build.opts $(OBJ_DIR)/build.opts

setup_all_internal_drm_opts:
	$(call echoBanner,Initialising build with all build options and internal DRM metadata handling)
	$(call setupBuildOpts,all_internal_drm_opts,libs)
	@echo '# All build options enabled, Internal DRM metadata.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=-DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_INTERNAL_DRM_HANDLING' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS=-lrt' >> $(OBJ_DIR)/build.opts

setup_all_opts:
	$(call echoBanner,Initialising build with all build options and external DRM metadata handling)
	$(call setupBuildOpts,all_opts,libs)
	@echo '# All build options enabled, external DRM metadata.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=-DABR_DISABLE_NON_TS_PTS_RESTAMPING -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_USE_STREAM_FLAGS -DABR_LOG_PRODUCTION' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS=-lrt' >> $(OBJ_DIR)/build.opts

setup_all32_opts:
	$(call echoBanner,Initialising build with all build options and external DRM metadata handling)
	$(call setupBuildOpts,all32_opts,libs32)
	@echo '# All build options enabled, external DRM metadata.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=$$(TARGET_BIT) -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_USE_STREAM_FLAGS' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS=$$(TARGET_BIT) -lrt' >> $(OBJ_DIR)/build.opts
	@echo 'TARGET_BIT=-m32' >> $(OBJ_DIR)/build.opts
	@echo 'TARGET_BIT_BOOST=cflags=-m32 cxxflags=-m32 address-model=32' >> $(OBJ_DIR)/build.opts

setup_release_opts:
	$(call echoBanner,Initialising build with all release options)
	$(call setupBuildOpts,release_opts,libs)
	@echo '# All release options enabled.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=-O2 -DNDEBUG -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_INTERNAL_DRM_HANDLING' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS=' >> $(OBJ_DIR)/build.opts

setup_pcshow_opts:
	$(call echoBanner,Initialising build with all PCShow options)
	$(call setupBuildOpts,pcshow_opts,libs)
	@echo '# PCShow build options enabled.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=-isystem $(LIBS_OBJ_DIR)/boost/include -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_USE_PUGI_XML -DABR_DISCARD_AUDIO_ON_MISSING_VIDEO -DABR_DISCARD_SUBTITLES_ON_MISSING_VIDEO' >>  $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS)' >>  $(OBJ_DIR)/build.opts
# need boost for this build, ukcfbuild3 has this installed in /usr/lib instead of /usr/lib64 so add path to lib to executables
	@echo 'CFLAG_LD_OPTS=-L$(LIBS_OBJ_DIR)/boost/lib -lboost_thread -lboost_system' >>  $(OBJ_DIR)/build.opts

setup_release_coverage_opts:
	$(call echoBanner,Initialising build with coverage release options)
	$(call setupBuildOpts,release_coverage_opts,libs)
	@echo '# Coverage release options enabled.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS=-DNDEBUG -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DWRITE_STREAM_STATISTICS -DABR_INTERNAL_DRM_HANDLING' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB= --coverage $$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS= -lrt -lgcov' >> $(OBJ_DIR)/build.opts

setup_player_opts:
	$(call echoBanner,Initialising build with player options)
	$(call setupBuildOpts,player_opts,libs)
	@echo '# Player options enabled.' > $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS= -fPIC -DABR_ASYNC_WANT_PARSED_STREAM_DETAILS_IN_REFRESH_STREAMS -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_USE_STREAM_FLAGS -DABR_INTERNAL_DRM_HANDLING' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_BUILD_OPTS_LIB= $$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti -DGTEST_HAS_RTTI=0' >> $(OBJ_DIR)/build.opts
	@echo 'CFLAG_LD_OPTS=' >> $(OBJ_DIR)/build.opts

setup_fuzzing_opts:
	$(call echoBanner,Initialising build with fuzzing build options)
	$(call setupBuildOpts,fuzzing_opts,libs)
	$(call echoBanner,$(CFLAG_BUILD_OPTS_LIB))
	cp build/build.opts $(OBJ_DIR)/build.opts

# Target to build all code in buildroot/%_opts
$(patsubst setup_%,build_%,$(SETUP_TARGETS)): build_%_opts: |setup_%_opts
	$(call echoBanner,Performing build with $* build options)
	$(MAKE) subdirs BUILDNAME=$* OBJ_DIR=$(OBJ_DIR) LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)

# Target to run unit tests in buildroot/%_opts
$(patsubst setup_%,test_%,$(SETUP_TARGETS)): test_%_opts: build_%_opts
	$(call echoBanner,Running tests with $* build options)
	$(call runUnitTests,$*_opts)

# Target to run unit and component tests in buildroot/%_opts
$(patsubst setup_%,alltest_%,$(SETUP_TARGETS)): alltest_%_opts: build_%_opts
	$(call echoBanner,Running all tests with $* build options)
	$(call runAllTests,$*_opts)

# Target to run component tests in buildroot/%_opts
$(patsubst setup_%,componenttest_%,$(SETUP_TARGETS)): componenttest_%_opts: build_%_opts
	$(call echoBanner,Running component tests with $* build options)
	$(call runComponentTests,$*_opts)

# Target to run unit tests in buildroot/%_opts
# CI version, failure does not stop the next test being run
$(patsubst setup_%,testCI_%,$(SETUP_TARGETS)): testCI_%_opts: build_%_opts
	$(call echoBanner,Running CI tests with $* build options)
	$(call runUnitTestsCI,$*_opts)

# Target to run unit and component tests in buildroot/%_opts
# CI version, failure does not stop the next test being run
$(patsubst setup_%,alltestCI_%,$(SETUP_TARGETS)): alltestCI_%_opts: build_%_opts
	$(call echoBanner,Running all CI tests with $* build options)
	$(call runAllTestsCI,$*_opts)

# Target to clean buildroot/%_opts
$(patsubst setup_%,clean_%,$(SETUP_TARGETS)): clean_%_opts: | setup_%_opts
	$(call echoBanner,Cleaning up with $* build options)
	$(MAKE) internalclean BUILDNAME=$* OBJ_DIR=$(OBJ_DIR) LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)

# Target to generate doxygen documentation for buildroot/%_opts
$(patsubst setup_%,doxygen_%,$(SETUP_TARGETS)): doxygen_%_opts: setup_%_opts
	$(call echoBanner,Running doxygen with $* build options)
	$(call createDir,$(OBJ_DIR)/doxygen/output)
	cd $(OBJ_DIR) && SRC_DIR=$(CURDIR) doxygen $(CURDIR)/$(DOXYGEN_DIR)/doxygen.conf

# Targets for "all builds", used for testallbuilds

build_allbuilds: build_all_opts build_all32_opts build_all_internal_drm_opts build_release_opts build_pcshow_opts

test_allbuilds: test_all_opts test_all32_opts test_all_internal_drm_opts test_release_opts test_pcshow_opts

alltest_allbuilds: alltest_all_opts alltest_all32_opts alltest_all_internal_drm_opts alltest_release_opts alltest_pcshow_opts

testCI_allbuilds: testCI_all_opts testCI_all32_opts testCI_all_internal_drm_opts testCI_release_opts testCI_pcshow_opts

alltestCI_allbuilds: alltestCI_all_opts alltestCI_all32_opts alltestCI_all_internal_drm_opts alltestCI_release_opts alltestCI_pcshow_opts

clean_allbuilds: clean_all_opts clean_all32_opts clean_all_internal_drm_opts clean_release_opts clean_pcshow_opts

# Tests for "everything", all combinations

build_everything: $(patsubst setup_%,build_%,$(SETUP_TARGETS))
test_everything: $(patsubst setup_%,test_%,$(SETUP_TARGETS))
alltest_everything: $(patsubst setup_%,alltest_%,$(SETUP_TARGETS))
clean_everything: $(patsubst setup_%,clean_%,$(SETUP_TARGETS))

# aliases to old targets, for compatibility with previous makefile and developer muscle memory

all: clean_default_opts build_default_opts doxygen_default_opts test_default_opts

# builds and runs unit tests with build/build.opts
tests: test_default_opts

# builds and runs unit and component tests with build/build.opts
alltests: alltest_default_opts

# builds and runs unit test with build/build.opts
unittests: test_default_opts

# builds and runs component test with build/build.opts
componenttests: componenttest_default_opts

# builds and runs tests for a variety of target systems
testallbuilds:
	@echo Checking everything compiles
	$(MAKE) build_allbuilds
	@echo Everything compiled, now testing
	$(MAKE) test_allbuilds
	@echo Testallbuilds finished successfully!

# builds and runs unit and component tests for release coverage target
releasealltests: alltest_release_coverage_opts

initialise_report_release_coverage_opts: build_release_coverage_opts
	# Initialise the coverage counters at zero for all code lines
	$(LCOV) --initial --capture --base-directory src -d $(OBJ_DIR)/src -o $(OBJ_DIR)/lcov_base.info

generate_report_release_coverage_opts: | setup_release_coverage_opts
	# Reads coverage data after tests have been run, then combine with baseline and filter out 3rd-party code, generate html version
	$(LCOV) -c -b src -d $(OBJ_DIR)/src -o $(OBJ_DIR)/lcov.info; \
	if [ -f $(OBJ_DIR)/lcov_base.info ]; then \
		$(LCOV) --add-tracefile $(OBJ_DIR)/lcov.info --add-tracefile $(OBJ_DIR)/lcov_base.info -o $(OBJ_DIR)/lcov_total.info; \
	else \
		cp $(OBJ_DIR)/lcov.info $(OBJ_DIR)/lcov_total.info; \
	fi; \
	$(LCOV) --remove $(OBJ_DIR)/lcov_total.info "/usr/*" "*pugixml*" -o $(OBJ_DIR)/lcov_filtered.info; \
	$(GENHTML) -o $(OBJ_DIR)/coverage $(OBJ_DIR)/lcov_filtered.info
	#generate LCOV summary report file
	$(LCOV) --summary $(OBJ_DIR)/lcov_filtered.info 2>&1 | grep -v "Reading tracefile" > "$(OBJ_DIR)/LcovSummary.txt"
	@echo Coverage report available in $(OBJ_DIR)/coverage/index.html

generatecoveragereport: initialise_report_release_coverage_opts
	$(MAKE) releasealltests
	$(MAKE) generate_report_release_coverage_opts

makedoxygen: doxygen_default_opts

prepareDefaultCI:
	-rm -rf $(CURDIR)/target/staged-reports

testDefaultCI: prepareDefaultCI alltestCI_default_opts
	mkdir -p $(CURDIR)/target/surefire-reports
	cp --verbose $(CURDIR)/target/staged-reports/* $(CURDIR)/target/surefire-reports/

prepareAllCI:
	-rm -rf $(CURDIR)/target/failsafe-reports
	-rm -rf $(CURDIR)/target/staged-reports

testAllCI: prepareAllCI testCI_allbuilds
	mv $(CURDIR)/target/staged-reports $(CURDIR)/target/failsafe-reports

coverageCI: initialise_report_release_coverage_opts alltestCI_release_coverage_opts generate_report_release_coverage_opts
	-rm -rf $(CURDIR)/target/coverage-report*
	mkdir -p $(CURDIR)/target/coverage-report/site/resources $(CURDIR)/target/coverage-reports
	mv --target-directory=$(CURDIR)/target/coverage-report/site/resources $(CURDIR)/buildroot/release_coverage_opts/coverage
	mv --target-directory=$(CURDIR)/target/coverage-report $(CURDIR)/buildroot/release_coverage_opts/LcovSummary.txt

buildPlayer:|setup_player_opts
	$(call echoBanner,Performing build with player build options)
	C_DEFINES=-fPIC make playerLibs BUILDNAME=player_opts OBJ_DIR=$(OBJ_DIR) LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)
	$(call createDir,$(OBJ_DIR)/test/AbrPlayer)
	$(MAKE) -C test/AbrPlayer --makefile=build.mk BUILD_OPTS=$(BUILD_OPTS) OBJ_DIR=$(OBJ_DIR)/test/AbrPlayer LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) VGCDRM_DIR=$(CURDIR)/test/Mocks/Vgcdrm SYSTEMCOMMON_DIR=$(CURDIR)/test/Mocks/Vgcdrm

runPlayer: buildPlayer
	$(call echoBanner,Running ABR Player Python GUI with $(OBJ_DIR)/test/AbrPlayer)
	cd test/AbrPlayer && LD_LIBRARY_PATH=$(OBJ_DIR)/test/AbrPlayer:/usr/local/lib python AbrPlayer.py

buildGstreamer:|setup_player_opts
	$(call echoBanner,Performing build with player build options)
	C_DEFINES=-fPIC make playerLibs BUILDNAME=player_opts OBJ_DIR=$(OBJ_DIR) LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)
	$(call createDir,$(OBJ_DIR)/test/GStreamerClient)
	$(MAKE) -C test/GStreamerClient --makefile=build.mk BUILD_OPTS=$(BUILD_OPTS) OBJ_DIR=$(OBJ_DIR)/test/GStreamerClient LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) VGCDRM_DIR=$(CURDIR)/test/Mocks/Vgcdrm SYSTEMCOMMON_DIR=$(CURDIR)/test/Mocks/Vgcdrm

runGstreamer: buildGstreamer
	$(call echoBanner,Running ABR Gstreamer plugin with $(OBJ_DIR)/test/GStreamerClient/GstApplication)
	GST_PLUGIN_PATH=$(OBJ_DIR)/test/GStreamerClient/ndsabrsrc1_0 LD_LIBRARY_PATH=$(OBJ_DIR)/test/GStreamerClient $(OBJ_DIR)/test/GStreamerClient/GstApplication/NdsAbrPlayer

runNetSim: build_default_opts
	$(call echoBanner,Running NetworkBehaviourSim with $(OBJ_DIR)/test/NetworkBehaviourSim/NetworkBehaviourSim)
	simClients=1 ; while [[ $$simClients -le 5 ]] ; do \
		pushd test/NetworkBehaviourSim && $(OBJ_DIR)/test/NetworkBehaviourSim/NetworkBehaviourSim Sim.ini sim$$simClients.log $$simClients ; popd; \
		pushd test/LogParser; \
		logClients=1 ; while [[ $$logClients -le $$simClients ]] ; do \
		   python logFileToHtmlPlot.py --type=Tester_Async --log=../NetworkBehaviourSim/sim$$simClients.log --startTime=20150101T0800 --output=sim$$simClients.$$logClients 2> ../NetworkBehaviourSim/simParse$$simClients.$$logClients.log; \
		   ((logClients = logClients + 1)); \
		done; \
		popd; \
		((simClients = simClients + 1)); \
	done;
	$(call echoBanner,Results available in test/LogParser/simX.X.page.html)

runNetSim1: build_default_opts
	$(call echoBanner,Running NetworkBehaviourSim with $(OBJ_DIR)/test/NetworkBehaviourSim/NetworkBehaviourSim)
	simClients=1; \
	pushd test/NetworkBehaviourSim && $(OBJ_DIR)/test/NetworkBehaviourSim/NetworkBehaviourSim Sim.ini sim$$simClients.log $$simClients ; popd; \
	pushd test/LogParser && python logFileToHtmlPlot.py --type=Tester_Async --log=../NetworkBehaviourSim/sim$$simClients.log --startTime=20150101T0800 --output=sim$$simClients.$$simClients 2> ../NetworkBehaviourSim/simParse$$simClients.$$simClients.log; popd;
	$(call echoBanner,Results available in test/LogParser/simX.X.page.html)

mostlyclean: $$cryptopp_clean $$curl_clean $$boost_clean $$zlib_clean $$openssl_clean
	for i in $(SUBDIRS); do $(MAKE) OBJ_DIR=$(OBJ_DIR)/$$i LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) -C $$i mostlyclean || exit $$?; done

# real clean that "make clean" will end up calling to do the real work
internalclean: $$cryptopp_clean $$curl_clean $$boost_clean $$zlib_clean  $$openssl_clean
	for i in $(SUBDIRS); do $(MAKE) OBJ_DIR=$(OBJ_DIR)/$$i LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) --makefile=build.mk -C $$i clean || exit $$?; done
	rm -rf $(OBJ_DIR)/$(DOXYGEN_DIR)/output/ $(OBJ_DIR)/$(DOXYGEN_DIR)/doxygen.log
	rm -rf $(OBJ_DIR)/coverage

release: clean
	#perl release.pl
	# replace with git process?
	@echo "Release doesn't do anything yet, try using git tags?"

cppcheck:
	@which cppcheck &>/dev/null; \
	if [ $$? -ne 0 ]; then \
		echo cppcheck not installed; \
	else \
	cppcheck --report-progress --xml --enable=all --suppressions-list=cppcheck-suppress.txt src/ -I inc/ -I src/inc/ -D ABR_NO_BOOST -D ABR_USE_DECODER_CLOCK -D LITTLE_ENDIAN 2> cppcheck-output.xml; \
        fi

buildFuzzingTool: build_fuzzing_opts

