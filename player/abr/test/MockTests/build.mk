BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
  ForEachCircularBufferEntryTest.cpp \
  H264PictureFinderTest.cpp \
  MockTests.cpp \
  PesFinderTest.cpp \
  SimpleTsDemuxTest.cpp \
  TsMock.cpp \
  TsPacketMock.cpp

GMOCK_DIR=../../libs/gmock/googlemock-release-1.7.0
GTEST_DIR=../../libs/gmock/googletest-release-1.7.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
COUNTER_OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COUNTER_SRCS))

INCLUDES=-I../../inc -I../../src/inc -I${GTEST_DIR}/include -I${GMOCK_DIR}/include -I../Tester -I../Mocks/Vgcdrm 
ifeq ($(TARGET),mips)
INCLUDES += -I$(ZLIB_DIR)/inc
endif
LIBS=../../src/libabr.a ../HttpClient/src/libhttpclient.a libgmock.a ../Mocks/Vgcdrm/libvgcdrm_mock.a
# gtest has to be the last library linked
LIBS:=$(subst libgmock.a, libgmock.a,$(LIBS))
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../../src -L../HttpClient/src

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
INCLUDES += -I$(ZLIB_DIR)/inc
LIBS += $(ZLIB_PATH)/libz.a
LDFLAGS += -L$(ZLIB_PATH)
else
CURL_LINKAGE = -lcurl
endif

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static  -lcurl
else
ifeq (,$(LIBS_OBJ_DIR))
LIBS += -lz
endif
endif

AllTests:$(OBJ_DIR)/MockTests

$(OBJ_DIR)/MockTests : $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/gmock_all.o: ${GMOCK_DIR}/src/gmock-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/libgmock.a:  $(OBJ_DIR)/gtest_all.o $(OBJ_DIR)/gmock_all.o
	${AR} -rv $@ $<

$(OBJ_DIR)/../Mocks/Vgcdrm/vgcdrm_mock.a: $(OBJ_DIR)/../Mocks/Vgcdrm/vgcdrm_mock.o
	${AR} -rv $@ $<

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.deps $(OBJ_DIR)/*.a $(OBJ_DIR)/MockTests

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: AllTests clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
