BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB -DCRYPTOPP_DISABLE_AESNI $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
	AbrDeliverProxySingleton.cpp \
	AbrLogOutputter.cpp \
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
	SessionCreator.cpp \
	Tester.cpp \
	TesterOptions.cpp \
	TesterOptionsParser.cpp \
	udpsender.cpp \
	LogFilenames.cpp

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
INCLUDES=-I../../inc -I../../src/inc -I../Mocks/Vgcdrm -I../HttpClient/src/inc
LIBS=../../src/libabr.a \
	../HttpClient/src/libhttpclient.a \
	../Mocks/Vgcdrm/libvgcdrm_mock.a
ifeq (,$(LIBS_OBJ_DIR))
LIBS+=../../libs/cryptopp/cryptopp563/cryptopp/libcryptopp.a
INCLUDES+=-I../../libs/cryptopp/cryptopp563/cryptopp
endif
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
LIBS+=$(LIBS_OBJ_DIR)/cryptopp/lib/libcryptopp.a
INCLUDES+=-I$(LIBS_OBJ_DIR)/cryptopp/include
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LIBS += $(ZLIB_PATH)/libz.a
LDFLAGS += -L$(ZLIB_PATH)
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

$(OBJ_DIR)/Tester: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps $(OBJ_DIR)/Tester LogFilenames.cpp

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp | generated_logFilenames
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

generated_logFilenames: LogFilenames.cpp

LogFilenames.cpp:
	../../utils/generateTesterSourceList.sh

.PHONY: clean mostlyclean generated_logFilenames

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
