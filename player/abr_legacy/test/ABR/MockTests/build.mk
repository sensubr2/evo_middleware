BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)
OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
  ForEachCircularBufferEntryTest.cpp \
  H264PictureFinderTest.cpp \
  MockTests.cpp \
  PcrSegmenterTest.cpp \
  PesFinderTest.cpp \
  SimpleTsDemuxTest.cpp \
  TsMock.cpp \
  TsPacketMock.cpp

GTEST_DIR=../gtest-1.6.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
COUNTER_OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COUNTER_SRCS))

SSPK_DIR ?= ..

INCLUDES=-I../inc -I../src/inc -I${GTEST_DIR}/include -I../Tester -I../Mocks/Vgcdrm 
ifeq ($(TARGET),mips)
INCLUDES += -I$(ZLIB_DIR)/inc
endif
LIBS=../src/libabr.a ../HttpClient/src/libhttpclient.a libgtest.a ../Mocks/Vgcdrm/vgcdrm_mock.a
ifneq (,$(findstring -DHOME_NETWORK_MS_SMOOTH_STREAMING,$(CFLAG_BUILD_OPTS)))
# gtest has to be the last library linked
LIBS:=$(subst libgtest.a,../SSPK_Wrapper/src/libsspkwrapper.a libgtest.a,$(LIBS))
endif
LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../src -L../HttpClient/src

ifeq ($(TARGET),mips)
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -static
endif

AllTests:$(OBJ_DIR)/MockTests

$(OBJ_DIR)/MockTests : $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -c $< -o $@

$(OBJ_DIR)/libgtest.a:  $(OBJ_DIR)/gtest_all.o
	${AR} -rv $@ $<

$(OBJ_DIR)/../Mocks/Vgcdrm/vgcdrm_mock.a: $(OBJ_DIR)/../Mocks/Vgcdrm/vgcdrm_mock.o
	${AR} -rv $@ $<

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.a $(OBJ_DIR)/MockTests

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

.PHONY: AllTests
