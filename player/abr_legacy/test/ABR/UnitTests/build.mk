BUILD_OPTS ?= ../../build.opts
include $(BUILD_OPTS)
OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)
SRCS= \
  AlignmentTest.cpp \
  AssetDetailTest.cpp \
  AssetTimelineTest.cpp \
  AssetTimelineResolverTest.cpp \
  AudioFrameHeaderParserTest.cpp \
  BandwidthPolicySnooper.cpp \
  BandwidthPolicyTest.cpp \
  BaseStructorCounterStats.cpp \
  BinaryPointerFileParserTest.cpp \
  BinaryPointerFileTest.cpp \
  BitrateSelectionRequirements.cpp \
  BufferReceiverCallbackHandler.cpp \
  BufferReceiverTest.cpp \
  BufferReceiverUTCNavigationEventTest.cpp \
  CastsTest.cpp \
  ChunkPreprocessorStub.cpp \
  ChunkTsDemuxTest.cpp \
  DashFileParserTest.cpp \
  DashSegmentTemplateTest.cpp \
  DeliveryPointAcquirerTest.cpp \
  DeliveryQueueStub.cpp \
  DownloadFromExpectations.cpp \
  DownloadM3u8FileParserTest.cpp \
  DownloadReceiverTest.cpp \
  DownloadDelivererTest.cpp \
  GroupedSegmentListTest.cpp \
  GuardedMemoryAllocator.cpp \
  HlsVodPositioningTests.cpp \
  HlsLivePositioningTests.cpp \
  ID3ParserTest.cpp \
  Main.cpp \
  M3u8ContentLoaderTest.cpp \
  M3u8FileParserTest.cpp \
  PandaBandwidthPolicyTest.cpp \
  PandaBufferReceiverTest.cpp \
  PidFinderTest.cpp \
  PmtParserTest.cpp \
  PointerFileAssetDetailTest.cpp \
  PointerFileParserTest.cpp \
  PortableObjectsNoBoostTest.cpp \
  PortableObjectsNoStlTest.cpp \
  PortableObjectsTest.cpp \
  PacedDelivererTest.cpp \
  SegmentDelivererTest.cpp \
  SegmenterTest.cpp \
  SegmentIdAndOffsetMsTest.cpp \
  SegmentRangeTest.cpp \
  SoftwarePCRTest.cpp \
  SubtitleTest.cpp \
  TestUrlBuilderFactory.cpp \
  TrivialPreprocessor.cpp \
  TSPacketTest.cpp \
  TSSegmentParserTest.cpp \
  URITest.cpp \
  UrlBuilderTest.cpp \
  UserCallLoggerTest.cpp \
  UtcTimeInstantTest.cpp \
  ValueHistoryTest.cpp \
  SystemCounterMock.cpp \
  ../Mocks/Vgcdrm/vgcdrm_mock.cpp \
  IsoBmffBoxParserTest.cpp \
  IsoBmffFileDelivererTest.cpp 


ifneq (,$(findstring DRM_MS_PLAYREADY,$(CFLAG_BUILD_OPTS)))
SRCS += SSPKWrapperTest.cpp \
		SSPKExceptionsTest.cpp
endif

# SSPK is not required for SystemCounterTest but it's profiled in at a higher level so must be included here
COUNTER_SRCS= SystemCounterTest.cpp ../Mocks/Vgcdrm/vgcdrm_mock.cpp


GTEST_DIR=../gtest-1.6.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
COUNTER_OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COUNTER_SRCS))

SSPK_DIR ?= ..

INCLUDES=-I../inc -I../src/inc -I${GTEST_DIR}/include -I../Tester -I../Mocks/Vgcdrm -I$(SSPK_DIR)/SSPK_Wrapper/inc -I$(SSPK_DIR)/SSPK_Wrapper/Platform/inc -I$(SSPK_DIR)/SSPK_Wrapper/Platform/Linux/inc -I$(SSPK_DIR)/SSPK_Wrapper/Platform/Linux/DRMimpl/XDrm -I$(SSPK_DIR)/SSPK-release-V1_5/Source/inc -I$(SSPK_DIR)/SSPK-release-V1_5/Source/Platform/inc
ifeq ($(TARGET),mips)
INCLUDES += -I$(ZLIB_DIR)/inc
endif
LIBS=../src/libabr.a ../HttpClient/src/libhttpclient.a libgtest.a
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

AllTests:$(OBJ_DIR)/UnitTests $(OBJ_DIR)/SystemCounterTests

$(OBJ_DIR)/SystemCounterTests: $(COUNTER_OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(COUNTER_OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

$(OBJ_DIR)/UnitTests: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -c $< -o $@

$(OBJ_DIR)/libgtest.a:  $(OBJ_DIR)/gtest_all.o
	${AR} -rv $@ $<

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.a $(OBJ_DIR)/UnitTests $(OBJ_DIR)/SystemCounterTests

clean: mostlyclean

$(OBJ_DIR)/BandwidthPolicySnooper.o: BandwidthPolicySnooper.cpp
	$(CXX) $(CFLAG_BUILD_OPTS_LIB) $(INCLUDES) -c $< -o $@


$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

.PHONY: AllTests
