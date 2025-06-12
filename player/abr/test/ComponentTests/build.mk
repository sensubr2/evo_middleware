BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk


OBJ_DIR ?= .
# Want to use CFLAG_BUILD_OPTS_LIB instead of CFLAG_BUILD_OPTS to get same rtti settings as library
# Don't want to compile with full optimisations and code coverage as compiler chokes on SegmentDelivererTest::fakeTSPacket (Pes bitstream type?)
# disable optimisations and coverage build - TODO: do we actually need this?
REMOVED_BUILD_OPTS=-O1 -O2 -O3 --coverage 
CFLAG_TEST_OPTS:=$(filter-out $(REMOVED_BUILD_OPTS),$(CFLAG_BUILD_OPTS_LIB))

CFLAGS=-Wall -Werror -c -g -rdynamic -DIS_$(ENDIAN)_ENDIAN -DCRYPTOPP_DISABLE_AESNI $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)

SRCS= ComponentTests.cpp \
	ComponentTestsRedirection.cpp \
	ComponentTestsShortFileContent.cpp \
	ComponentTestsLiveContent.cpp \
	ComponentTestsOnlyForHls.cpp \
	ComponentTestsScrambledContent.cpp \
	ComponentTestsHLSv4.cpp \
	ComponentTestProxies.cpp \
	ContentRetrievalProxies.cpp \
	Configs.cpp \
	DeliveryProxies.cpp \
	SelectionProxies.cpp \
	UrlRedirection.cpp \
	main.cpp

GMOCK_DIR=../../libs/gmock/googlemock-release-1.7.0
GTEST_DIR=../../libs/gmock/googletest-release-1.7.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))

INCLUDE_PATHS = \
	../../src/inc \
	../../inc \
	../HttpClient/src/inc \
	${GTEST_DIR}/include \
	${GMOCK_DIR}/include \
	Frameworks \
	../Tester \
	../Mocks/Vgcdrm \
	Adaptors

ifdef ZLIB_DIR
INCLUDE_PATHS += $(ZLIB_DIR)/inc
endif

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LIBS= ./Adaptors/libcomponenttestadaptors.a ../../src/libabr.a ../HttpClient/src/libhttpclient.a libgmock.a ../Mocks/Vgcdrm/libvgcdrm_mock.a

ifeq (,$(LIBS_OBJ_DIR))
# Adding Crypto++ here would break STB_SW makecomponent.sh build. That doesn't compile Crypto++ so there is nothing to link against.
# Instead we just don't use Crypto++ in this case.
CFLAG_BUILD_OPTS += -DSKIP_CRYPTOPP
endif

# libgmock has to be the last library linked
LIBS:=$(subst libgmock.a, libgmock.a,$(LIBS))
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../src -L../HttpClient/src

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))

LIBS+=$(LIBS_OBJ_DIR)/cryptopp/lib/libcryptopp.a
INCLUDES+=-I$(LIBS_OBJ_DIR)/cryptopp/include

CURL_INCLUDE_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --cflags)
INCLUDES+=-DCURL_STATICLIB $(CURL_INCLUDE_OPTS)
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/libz.a
else
INCLUDES+=-DCURL_STATICLIB -I$(CURL_PATH)/include
CURL_LINKAGE = -static -lcurl -lz
endif

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static -lcurl
endif

$(OBJ_DIR)/ComponentTests: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -g -o $@ -rdynamic $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)	

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/gmock_all.o: ${GMOCK_DIR}/src/gmock-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/libgmock.a:  $(OBJ_DIR)/gtest_all.o $(OBJ_DIR)/gmock_all.o
	${AR} -rv $@ $<

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps  $(OBJ_DIR)/ComponentTests $(OBJ_DIR)/libgmock.a $(OBJ_DIR)/gtest_all.o $(OBJ_DIR)/gmock_all.o

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
