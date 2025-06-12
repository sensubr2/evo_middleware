#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name	:  ffmpeg_base_config.mk
#  Version		:
#  Type of file :  makefile
#  Project		:
#  Description	:  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name \		Description
#  ---- \		-----------
#  COMPONENT_C_FILES	Exported list of ".c" files to be compiled,
# \ \	including relative path
#
##############################################################################

FFMPEG_BASE_PARAMS:=
FFMPEG_TARGET_ARCH:=
FFMPEG_CROSS_PREFIX:=
FFMPEG_COMPILATION_TYPE:=
FFMPEG_MEM_ANALYZER:=
FFMPEG_TIMING_ANALYZER:=
FFMPEG_OPTIONAL_PARSERS:=
FFMPEG_HTTP_LIB:=
FFMPEG_MIPS_EXTENSION:=
FFMPEG_DISABLE_LOGGING:=

FFMPEG_BASE_PARAMS:= \
--disable-ffprobe \
--disable-ffplay \
--disable-ffmpeg \
--disable-vaapi \
--disable-vdpau \
--disable-dxva2 \
--disable-avfilter \
--disable-avdevice \
--disable-swscale \
--disable-swscale-alpha \
--disable-encoders \
--disable-decoders \
--disable-hwaccels \
--disable-muxers \
--disable-bsfs \
--disable-protocols \
--enable-protocol=file \
--disable-devices \
--disable-parsers \
--enable-parser=mpegaudio \
--enable-parser=mpegvideo \
--disable-filters \
--disable-pthreads \
--disable-asm \
--disable-muxers \
--disable-demuxers \
--enable-demuxer=srt \
--enable-demuxer=flv \
--enable-demuxer=avi \
--enable-demuxer=wav \
--enable-demuxer=swf \
--enable-demuxer=mp3 \
--enable-demuxer=mpeg \
--enable-demuxer=mpegps \
--enable-demuxer=mpegts \
--enable-demuxer=mpegvideo \
--enable-demuxer=vc1 \
--enable-demuxer=h264 \
--enable-demuxer=aac \
--enable-demuxer=ac3 \
--enable-demuxer=eac3 \
--enable-demuxer=dts \
--enable-demuxer=pcm_alaw \
--enable-demuxer=pcm_f32be \
--enable-demuxer=pcm_f32le \
--enable-demuxer=pcm_f64be \
--enable-demuxer=pcm_f64le \
--enable-demuxer=pcm_mulaw \
--enable-demuxer=pcm_s16be \
--enable-demuxer=pcm_s16le \
--enable-demuxer=pcm_s24be \
--enable-demuxer=pcm_s24le \
--enable-demuxer=pcm_s32be \
--enable-demuxer=pcm_s32le \
--enable-demuxer=pcm_s8 \
--enable-demuxer=pcm_u16be \
--enable-demuxer=pcm_u16le \
--enable-demuxer=pcm_u24be \
--enable-demuxer=pcm_u24le \
--enable-demuxer=pcm_u32be \
--enable-demuxer=pcm_u32le \
--enable-demuxer=pcm_u8 \
--enable-bsf=h264_mp4toannexb \
--disable-doc \
--disable-sse \
--malloc-prefix=AVCU_MEM_ \
--target-os=linux \


ifneq ($(FFMPEG_SOURCE_BASE), ffmpeg-4.2.2)
FFMPEG_BASE_PARAMS+= --disable-ffserver
FFMPEG_BASE_PARAMS+= --disable-rdft
FFMPEG_BASE_PARAMS+= --disable-fastdiv
FFMPEG_BASE_PARAMS+= --disable-dct
FFMPEG_BASE_PARAMS+= --disable-fft
FFMPEG_BASE_PARAMS+= --disable-mdct
FFMPEG_BASE_PARAMS+= --enable-expose-index-existance
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
FFMPEG_BASE_PARAMS+=--cc="gcc -m32"
endif

ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
FFMPEG_BASE_PARAMS+= --disable-aandct
FFMPEG_BASE_PARAMS+= --disable-lpc
FFMPEG_BASE_PARAMS+= --disable-golomb
endif

ifneq ($(LINK_TYPE), static)
FFMPEG_COMPILATION_TYPE:= --enable-shared --disable-static
ifneq (,$(filter $(ARCH),sh4 sh))
FFMPEG_BASE_PARAMS += --enable-pic
endif
endif

FFMPEG_TARGET_ARCH:= --arch=$(shell echo $(ARCH) | cut -d "-" -f1-1)
ifeq ($(ARCH), arm)
ifeq ($(BIT64),on)
FFMPEG_TARGET_ARCH:= --arch=arm64
endif
endif

ifneq ($(COMPILER_ROOT), )
ifneq ($(COMPILER_PREFIX), )
FFMPEG_CROSS_PREFIX:= --cross-prefix=$(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-
FFMPEG_COMPILATION_TYPE+=--extra-cflags='$(RPM_OPT_FLAGS)'
FFMPEG_COMPILATION_TYPE+=--extra-ldflags='$(RPM_OPT_FLAGS)'
else
ifeq ($(ARCH), mips)
ifeq ($(NDS_PLATFORM_ENDIAN), LittleEndian)
FFMPEG_MIPS_EXTENSION:=el
endif
endif
FFMPEG_CROSS_PREFIX:= --cross-prefix=$(COMPILER_ROOT)/bin/$(ARCH)$(FFMPEG_MIPS_EXTENSION)-linux-
endif
endif

ifeq ($(MEM_ANALYZER), YES)
FFMPEG_MEM_ANALYZER:= --enable-analyze-mem
endif

ifeq ($(TIMING_ANALYZER), YES)
FFMPEG_TIMING_ANALYZER:= --enable-analyze-timing
endif
ifeq ($(CHUNKED_INDEX), YES)
FFMPEG_CHUNKED_INDEX:= --enable-chunked-index
endif

ifeq ($(NDS_PARSERS), ffmpeg)
FFMPEG_OPTIONAL_PARSERS := --enable-demuxer=asf
FFMPEG_OPTIONAL_PARSERS += --enable-demuxer=mov
FFMPEG_OPTIONAL_PARSERS += --enable-demuxer=matroska
FFMPEG_BASE_PARAMS+= --disable-zlib
FFMPEG_BASE_PARAMS+= --disable-bzlib
endif

ifeq ($(HTTP_LIB), ffmpeg)
FFMPEG_HTTP_LIB:= --enable-protocol=http
endif

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),release)
ifneq ($(FFMPEG_SOURCE_BASE), ffmpeg-4.2.2)
FFMPEG_DISABLE_LOGGING := --enable-ffmpeg-logging-disabling
endif
FFMPEG_BASE_PARAMS+= --disable-debug
else
FFMPEG_BASE_PARAMS+= --disable-optimizations
endif

ifneq ($(FFMPEG_SOURCE_BASE), ffmpeg)
FFMPEG_BASE_PARAMS+= --disable-swresample
endif

ifeq ($(FEATURE_THUMBNAIL_SCRUBBING),used)
FFMPEG_BASE_PARAMS+= --enable-swscale
FFMPEG_BASE_PARAMS+= --enable-decoder=h264
FFMPEG_BASE_PARAMS+= --enable-decoder=hevc
FFMPEG_BASE_PARAMS+= --enable-demuxer=mov
endif

###################
# End of Makefile #
###################
