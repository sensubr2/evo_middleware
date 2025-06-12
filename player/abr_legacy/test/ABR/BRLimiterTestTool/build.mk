BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(CFLAG_BUILD_OPTS) -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS)
SRCS=tester.cpp  BitratePolicy.cpp ../Mocks/Vgcdrm/vgcdrm_mock.cpp
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../inc -I../src/inc -I../HttpClient/src/inc -I../Mocks/Vgcdrm
LIBS=../src/libabr.a ../HttpClient/src/libhttpclient.a
ifneq (,$(findstring -DHOME_NETWORK_MS_SMOOTH_STREAMING,$(CFLAG_BUILD_OPTS)))
LIBS+=../SSPK_Wrapper/src/libsspkwrapper.a
endif
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))
LDFLAGS=-L../src -L../HttpClient/src

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static
endif

$(OBJ_DIR)/BRLimiter: $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/BRLimiter

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
