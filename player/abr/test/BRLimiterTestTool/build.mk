BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(CFLAG_BUILD_OPTS) -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS)
SRCS=tester.cpp  BitratePolicy.cpp
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../../inc -I../../src/inc -I../HttpClient/src/inc -I../Mocks/Vgcdrm
LIBS=../../src/libabr.a ../HttpClient/src/libhttpclient.a ../Mocks/Vgcdrm/libvgcdrm_mock.a
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))
LDFLAGS=-L../../src -L../HttpClient/src

ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/libz.a
else
CURL_LINKAGE = -static -lcurl -lz
endif

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static
endif

$(OBJ_DIR)/BRLimiter: $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps $(OBJ_DIR)/BRLimiter

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
