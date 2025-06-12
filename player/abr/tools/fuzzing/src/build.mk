BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
include ../../../src/depends.mk

OBJ_DIR ?= .

# Want to use CFLAG_BUILD_OPTS_LIB instead of CFLAG_BUILD_OPTS to get same rtti settings as library
# disable optimisations and coverage build
REMOVED_BUILD_OPTS=-O1 -O2 -O3 --coverage 
CFLAG_FUZZER_OPTS:=$(filter-out $(REMOVED_BUILD_OPTS),$(CFLAG_BUILD_OPTS_LIB))
ifeq (1, $(shell expr `$(CC) -dumpversion | cut -f1,2 -d.` \>= 4.7))
CFLAG_FUZZER_OPTS+=-Wno-error=unused-local-typedefs
endif


CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_FUZZER_OPTS)
# Note: pch.cpp must appear here first
SRCS_M3U8 := aflM3u8FileParser.cpp
SRCS_HLS_SEG := aflTSSegmentParser.cpp
SRCS_MPD := aflDashFileParser.cpp
SRCS_ISOBMFF := aflIsoBmffSegmentParser.cpp

OBJS_M3U8 = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS_M3U8))
OBJS_HLS_SEG = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS_HLS_SEG))
OBJS_MPD = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS_MPD))
OBJS_ISOBMFF = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS_ISOBMFF))

INCLUDE_PATHS= \
	../../../inc \
	../../../src/inc \

ifdef ZLIB_DIR
INCLUDE_PATHS += $(ZLIB_DIR)/inc
endif

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LIBS=../../../src/libabr.a ../../../test/HttpClient/src/libhttpclient.a

LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../../../src -L../../HttpClient/src

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/libz.a
else
CURL_LINKAGE = -static -lcurl -lz
endif

ifdef NDS_BUILD_SYSTEM
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -lcurl
endif

all:$(OBJ_DIR)/aflM3u8FileParser $(OBJ_DIR)/aflTSSegmentParser $(OBJ_DIR)/aflDashFileParser $(OBJ_DIR)/aflIsoBmffSegmentParser

$(OBJ_DIR)/aflM3u8FileParser: $(OBJS_M3U8) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS_M3U8) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/aflTSSegmentParser: $(OBJS_HLS_SEG) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS_HLS_SEG) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/aflDashFileParser: $(OBJS_MPD) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS_MPD) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/aflIsoBmffSegmentParser: $(OBJS_ISOBMFF) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS_ISOBMFF) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.deps $(OBJ_DIR)/*.a $(OBJ_DIR)/aflM3u8FileParser $(OBJ_DIR)/aflTSSegmentParser $(OBJ_DIR)/aflDashFileParser $(OBJ_DIR)/aflIsoBmffSegmentParser

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: all clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS_M3u8:.o=.deps) $(OBJS_HLS_SEG:.o=.deps) $(OBJS_MPD:.o=.deps) $(OBJS_ISOBMFF:.o=.deps)
