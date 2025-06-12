BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB -DABR_TESTER_CRYPTOPP $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
	AbrDeliverProxySingleton.cpp \
	AbrLogOutputter.cpp \
	AbrReceiveProxySingleton.cpp \
	AbrSession.cpp \
	AbrSessionFactory.cpp \
	AlignmentChecker.cpp \
	DecryptionKeyRetriever.cpp \
	DeliveryVerifier.cpp \
	SSTSBuilder.cpp \
	HandlerRegistration.cpp \
	WebInterface.cpp \
	WebInterfaceImpl.cpp \
	XmlResponseDocument.cpp \
	Tester.cpp \
	udpsender.cpp \
	LogFilenames.cpp \
	../Mocks/Vgcdrm/vgcdrm_mock.cpp

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../inc -I../src/inc -I../cryptopp561 -I../Mocks/Vgcdrm -I../HttpClient/src/inc
LIBS=../src/libabr.a \
	 ../HttpClient/src/libhttpclient.a \
	 ../cryptopp561/libcryptopp.a 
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

$(OBJ_DIR)/Tester: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/Tester LogFilenames.cpp

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp | generated_logFilenames
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

generated_logFilenames: LogFilenames.cpp

LogFilenames.cpp:
	../generateTesterSourceList.sh

.PHONY: clean mostlyclean generated_logFilenames
