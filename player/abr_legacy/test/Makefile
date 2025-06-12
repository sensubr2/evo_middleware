DEBUG=-g
CFLAGS=-Wall -Werror -c $(DEBUG)
INCLUDES=-I../inc/ -I./inc

# Makefile for ABR
#
# Example usage:
#
# make                        (Builds for local machine)
# make TARGET=mips            (Builds for little endian MIPS)
# make TARGET=mips ENDIAN=BIG (Builds for big endian MIPS)
#
# MIPS builds expect to find cross compiler and libcurl in ~/MipsBits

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
  export CXX=g++
endif

OBJS = $(SRCS:.cpp=.o)

SUBDIRS=ABR

DOXYGEN_DIR=doxygen

BUILDNAME=default

.PHONY: subdirs $(SUBDIRS)

subdirs: $(SUBDIRS)

all: clean subdirs cppcheck doxygen

$(SUBDIRS):
	$(MAKE) -C $@

tests: subdirs
	cd ABR/UnitTests && ./UnitTests --gtest_output=xml:${BUILDNAME}.xml;
	cd ABR/MockTests && ./MockTests --gtest_output=xml:MockTests_${BUILDNAME}.xml;
	if [ -e ABR/UnitTests/SystemCounterTests ]; then \
		cd ABR/UnitTests && ./SystemCounterTests --gtest_output=xml:SystemCounter_${BUILDNAME}.xml; \
	fi
	
alltests: tests
	cd ABR/ComponentTests && ./ComponentTests --gtest_output=xml:release_componenttests.xml

releasealltests:
	@echo ""
	@echo "=========================================="
	@echo "  Testing build with all release options  "
	@echo "=========================================="
	@echo ""
	echo '# All release options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DNDEBUG -DABR_GET_RESPONSE_HEADER_SUPPORTED -DWRITE_STREAM_STATISTICS' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB= --coverage $$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=' -lrt -lgcov >> build.opts
	make clean
	make alltests

	@echo ""
	@echo "========================================="
	@echo "  Resetting default build options        "
	@echo "========================================="
	@echo ""
# Restores build.opts to default svn settings
	svn revert --non-interactive build.opts

releaseHSSOnly:
	@echo ""
	@echo "=========================================="
	@echo "  Testing build with HSS only release options  "
	@echo "=========================================="
	@echo ""
	echo '# All release options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DNDEBUG -DABR_NO_BOOST -DABR_DISABLE_DEMUX -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DHOME_NETWORK_MS_SMOOTH_STREAMING -DMS_SMOOTH_STREAMING_ABR_TEST_CODE_ONLY -DDRM_MS_PLAYREADY -DWRITE_STREAM_STATISTICS' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=' >> build.opts
	make clean
	make alltests

	@echo ""
	@echo "========================================="
	@echo "  Resetting default build options        "
	@echo "========================================="
	@echo ""
# Restores build.opts to default svn settings
	svn revert --non-interactive build.opts


onlygeneratecoveragereport:
	cd ABR && lcov -c -d src -o lcov.info
	cd ABR && genhtml -o coverage lcov.info
	
generatecoveragereport: 
	make releasealltests
	make onlygeneratecoveragereport
	
testallbuilds:
	@echo ""
	@echo "========================================"
	@echo "  Testing build with all build options  "
	@echo "========================================"
	@echo ""
	echo '# All build options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DHOME_NETWORK_MS_SMOOTH_STREAMING -DMS_SMOOTH_STREAMING_ABR_TEST_CODE_ONLY -DDRM_MS_PLAYREADY -DABR_GET_RESPONSE_HEADER_SUPPORTED' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=-lrt' >> build.opts
	make clean
	make tests BUILDNAME=all_opts

	@echo ""
	@echo "=========================================="
	@echo "  Testing build with all release options  "
	@echo "=========================================="
	@echo ""
	echo '# All release options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_NO_STL -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_ENABLE_HLS_M3U8_SUPPORT -DNDEBUG' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=' >> build.opts
	make clean
	make tests BUILDNAME=release_opts

	@echo ""
	@echo "========================================="
	@echo "  Testing build with all viasat options  "
	@echo "========================================="
	@echo ""
	echo '# Viasat build options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_NO_STL -DABR_NO_BOOST -DABR_USE_DECODER_CLOCK -DABR_STANDARD_MALLOC' > build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=' >> build.opts
	make clean
	make tests BUILDNAME=viasat_opts

	@echo ""
	@echo "=========================================="
	@echo "  Testing build with all android options  "
	@echo "=========================================="
	@echo ""
	echo '# Android build options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_NO_STL -DABR_NO_BOOST -DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> build.opts
	echo 'CFLAG_LD_OPTS=' >> build.opts
	make clean
	make tests BUILDNAME=android_opts

	@echo ""
	@echo "========================================="
	@echo "  Testing build with all pcshow options  "
	@echo "========================================="
	@echo ""
	echo '# PCShow build options enabled.' > build.opts
	echo 'CFLAG_BUILD_OPTS=-DABR_STANDARD_MALLOC -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_USE_PUGI_XML -DABR_GET_RESPONSE_HEADER_SUPPORTED' >> build.opts
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS)' >> build.opts
# need boost for this build, ukcfbuild3 has this installed in /usr/lib instead of /usr/lib64 so add path to lib to executables
	echo 'CFLAG_LD_OPTS=-lboost_thread -Xlinker -rpath=/usr/lib' >> build.opts
	make clean
	make tests BUILDNAME=pcshow_opts

	@echo ""
	@echo "========================================="
	@echo "  Resetting default build options        "
	@echo "========================================="
	@echo ""
# Restores build.opts to default svn settings
	svn revert --non-interactive build.opts

mostlyclean:
	for i in $(SUBDIRS); do $(MAKE) -C $$i mostlyclean || exit $$?; done

clean:
	for i in $(SUBDIRS); do $(MAKE) -C $$i clean || exit $$?; done
	rm -rf $(DOXYGEN_DIR)/output/ $(DOXYGEN_DIR)/doxygen.log
	rm -rf ABR/coverage

makedoxygen:
	doxygen $(DOXYGEN_DIR)/doxygen.conf

release: clean
	perl release.pl

cppcheck:
	@which cppcheck &>/dev/null; \
	if [ $$? -ne 0 ]; then \
		echo cppcheck not installed; \
	else \
	cppcheck --report-progress --xml --enable=all --suppressions-list=cppcheck-suppress.txt ABR/src/ -I ABR/inc/ -I ABR/src/inc/ -D ABR_NO_BOOST -D ABR_NO_STL -D ABR_USE_DECODER_CLOCK -D LITTLE_ENDIAN 2> cppcheck-output.xml; \
        fi
