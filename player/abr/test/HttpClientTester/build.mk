BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB -DABR_TESTER_CRYPTOPP $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
	HttpClientTester.cpp \
	HttpAsyncHostInterface.cpp

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../../inc -I../../src/inc -I../Mocks/Vgcdrm -I../HttpClient/src/inc
LIBS= ../../src/libabr.a\
	 ../HttpClient/src/libhttpclient.a \
	 ../Mocks/Vgcdrm/libvgcdrm_mock.a
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/libz.a
else
CURL_LINKAGE = -static -lcurl -lz
endif

LDFLAGS=$(foreach lib, $(LIBS), $(addprefix -L,$(basename $(lib))))

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static -lcurl
endif

# On versions of GCC > 4.6, unused but set variables trigger a warning, which
# we are then turning into an error. Curl has such a variable, but since it
# is 3rd party code we will ignore it...
CFLAGS+=-Wno-unused-but-set-variable

$(OBJ_DIR)/HttpClientTester: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps $(OBJ_DIR)/HttpClientTester

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
