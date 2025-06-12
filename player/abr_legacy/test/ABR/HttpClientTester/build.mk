BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB -DABR_TESTER_CRYPTOPP $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
	HttpClientTester.cpp \
	../HttpClient/src/HttpAsyncContentDownloadNoProxy.cpp \
	DisableHttpSyncDownload.cpp \
    ../Mocks/Vgcdrm/vgcdrm_mock.cpp

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../inc -I../src/inc -I../Mocks/Vgcdrm -I../HttpClient/src/inc
LIBS=../src/libabr.a \
	 ../HttpClient/src/libhttpclient.a
ifneq (,$(findstring -DHOME_NETWORK_MS_SMOOTH_STREAMING,$(CFLAG_BUILD_OPTS)))
LIBS+=../SSPK_Wrapper/src/libsspkwrapper.a
endif
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=$(foreach lib, $(LIBS), $(addprefix -L,$(basename $(lib))))

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static
endif

$(OBJ_DIR)/HttpClientTester: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/HttpClientTester

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

.PHONY: clean mostlyclean
