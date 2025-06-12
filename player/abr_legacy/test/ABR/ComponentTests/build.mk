BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -rdynamic -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB -DABR_TESTER_CRYPTOPP $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)

SRCS= ComponentTests.cpp \
	ComponentTestProxies.cpp \
	Frameworks/CallbackChecker.cpp \
	../Mocks/Vgcdrm/vgcdrm_mock.cpp \
	main.cpp

GTEST_DIR=../gtest-1.6.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))

INCLUDES=-I../inc -I../src/inc   -I../HttpClient/src/inc -I${GTEST_DIR}/include -I../cryptopp561 -IFrameworks -I../Tester -I../Mocks/Vgcdrm
ifeq ($(TARGET),mips)
INCLUDES += -I$(ZLIB_DIR)/inc
endif

LIBS=../src/libabr.a ../HttpClient/src/libhttpclient.a libgtest.a 
ifneq (,$(findstring -DHOME_NETWORK_MS_SMOOTH_STREAMING,$(CFLAG_BUILD_OPTS)))
# gtest has to be the last library linked
LIBS:=$(subst libgtest.a,../SSPK_Wrapper/src/libsspkwrapper.a libgtest.a,$(LIBS))
endif
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=$(foreach lib, $(LIBS), $(addprefix -L,$(basename $(lib))))
LDFLAGS=-L../src -L../HttpClient/src

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static
endif

$(OBJ_DIR)/ComponentTests: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -g -o $@ -rdynamic $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)	

-include $(SRCS:.cpp=.deps)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX}  -g $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -c $< -o $@

$(OBJ_DIR)/libgtest.a:  $(OBJ_DIR)/gtest_all.o
	${AR} -rv $@ $<

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/ComponentTests $(OBJ_DIR)/libgtest.a $(OBJ_DIR)/gtest_all.o

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	$(CXX) -MM $(CFLAGS) $(INCLUDES) $< > $*.deps

