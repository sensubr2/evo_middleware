BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

# Want to use CFLAG_BUILD_OPTS_LIB instead of CFLAG_BUILD_OPTS to get same rtti settings as library
# Don't want to compile with full optimisations and code coverage as compiler chokes on SegmentDelivererTest::fakeTSPacket (Pes bitstream type?)
# disable optimisations and coverage build
REMOVED_BUILD_OPTS=-O1 -O2 -O3 --coverage
CFLAG_TEST_OPTS:=$(filter-out $(REMOVED_BUILD_OPTS),$(CFLAG_BUILD_OPTS_LIB))
ifeq (1, $(shell expr `$(CC) -dumpversion | cut -f1,2 -d.` \>= 4.7))
CFLAG_TEST_OPTS+=-Wno-error=unused-local-typedefs
endif

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_TEST_OPTS)
# Note: pch.cpp must appear here first
SRCS := pch.cpp
SRCS += AbrTest.cpp
SRCS += AdtsFinderTest.cpp
SRCS += AlignmentTest.cpp
SRCS += AsyncNetworkFacingTests.cpp
SRCS += AudioFrameHeaderParserTest.cpp
SRCS += AudioSegmentTest.cpp
SRCS += BandwidthPolicySnooper.cpp
SRCS += BandwidthPolicyTest.cpp
SRCS += BaseStructorCounterStats.cpp
SRCS += BitScatterCursorTest.cpp
SRCS += BufferManagerTest.cpp
SRCS += CastsTest.cpp
SRCS += ChunkTest.cpp
SRCS += ChunkTsDemuxTest.cpp
SRCS += CopyTransferHandlerTest.cpp
SRCS += CustomTestLogger.cpp
SRCS += DashDescriptorTest.cpp
SRCS += DashEventStreamTest.cpp
SRCS += DashFileParserTest.cpp
SRCS += DashPeriodTest.cpp
SRCS += DashProtocolTest.cpp
SRCS += DashSegmentDefaultTest.cpp
SRCS += DashSegmentTemplateTest.cpp
SRCS += DashStreamIdMappingTest.cpp
SRCS += DateRangeParserTest.cpp
SRCS += DeliveryQueueStub.cpp
SRCS += DeliverySlotTest.cpp
SRCS += DocTypeSnifferTest.cpp
SRCS += FragmentTransferHandlerTest.cpp
SRCS += GroupedSegmentListTest.cpp
SRCS += GuardedMemoryAllocator.cpp
SRCS += H264PictureFinderUnitTest.cpp
SRCS += HlsProtocolTest.cpp
SRCS += HlsProtocolTest_RefreshSubchannelsFails.cpp
SRCS += HlsProtocolVariantTests.cpp
SRCS += ID3ParserTest.cpp
SRCS += IsoBmffBoxParserTest.cpp
SRCS += IsoBmffFragmentTest.cpp
SRCS += IsoBmffSegmentParserTest.cpp
SRCS += LabelStreamTest.cpp
SRCS += LoggingTest.cpp
SRCS += M3u8ContentLoaderTest.cpp
SRCS += M3u8ExtStreamInfRepresentationTest.cpp
SRCS += M3u8FileParserTest.cpp
SRCS += M3u8TimelineTest.cpp
SRCS += Main.cpp
SRCS += MonotonicClockTest.cpp
SRCS += NoRttiHelpersTest.cpp
SRCS += PandaBandwidthPolicyTest.cpp
SRCS += PesFinderTest.cpp
SRCS += PidFinderTest.cpp
SRCS += PlayReadyCencBackwardCompatibilityTest.cpp
SRCS += PmtParserTest.cpp
SRCS += PortableObjectsNoBoostTest.cpp
SRCS += PortableObjectsTest.cpp
SRCS += PortableObjectsXmlTest.cpp
SRCS += PresentationTimelineTest.cpp
SRCS += ProtocolSelectorTest.cpp
SRCS += ResponseHandlerTest.cpp
SRCS += SegmenterTest.cpp
SRCS += SoftwarePCRTest.cpp
SRCS += StartCodeFinderTest.cpp
SRCS += StateOperationsTests.cpp
SRCS += StringOverlayTest.cpp
SRCS += SubtitleTest.cpp
SRCS += SystemCounterAlgTest.cpp
SRCS += SystemCounterMock.cpp
SRCS += TSPacketSCTest.cpp
SRCS += TSPacketTest.cpp
SRCS += TSSegmentParserTest.cpp
SRCS += TestUrlBuilderFactory.cpp
SRCS += TextFileDetectorTest.cpp
SRCS += TextScatterCursorTest.cpp
SRCS += TimedWorkQueueTest.cpp
SRCS += URITest.cpp
SRCS += URICombineTest.cpp
SRCS += UnpacedDelivererTest.cpp
SRCS += UrlBuilderTest.cpp
SRCS += UserCallLoggerTest.cpp
SRCS += UtcTimeInstantTest.cpp
SRCS += ValueHistoryTest.cpp
SRCS += fuzzingDash.cpp
SRCS += fuzzingHLS.cpp
SRCS += UnitTestCommon.cpp

TESTS_COMMON_SRCS := AsyncEventTestFramework.cpp
TESTS_COMMON_SRCS += AsyncNetworkFacingBase.cpp
TESTS_COMMON_SRCS += AsyncNetworkFacingInterface.cpp
TESTS_COMMON_SRCS += AsyncNetworkFacingTestHelper.cpp
TESTS_COMMON_SRCS += DashTestHelper.cpp
TESTS_COMMON_SRCS += FakeAsyncDownloadRequest.cpp
TESTS_COMMON_SRCS += FakeDeliveryQueue.cpp
TESTS_COMMON_SRCS += FakeDynamicWebContent.cpp
TESTS_COMMON_SRCS += FakeWebContent.cpp
TESTS_COMMON_SRCS += FakeWebServer.cpp
TESTS_COMMON_SRCS += HlsTestHelper.cpp
TESTS_COMMON_SRCS += IsoBmffBoxHelper.cpp
TESTS_COMMON_SRCS += OnDiskWebContent.cpp
TESTS_COMMON_SRCS += HttpAsyncContentDownload.cpp

COUNTER_SRCS= SystemCounterTest.cpp

GMOCK_DIR=../../libs/gmock/googlemock-release-1.7.0
GTEST_DIR=../../libs/gmock/googletest-release-1.7.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
COUNTER_OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COUNTER_SRCS))
TESTS_COMMON_OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(TESTS_COMMON_SRCS))

INCLUDE_PATHS= \
	../../inc \
	../../src/inc \
	${GTEST_DIR}/include \
	${GMOCK_DIR}/include \
	../Tester \
	../Mocks/Vgcdrm

ifdef ZLIB_DIR
INCLUDE_PATHS += $(ZLIB_DIR)/inc
endif

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LIBS=../../src/libabr.a ../HttpClient/src/libhttpclient.a libgmock.a ../Mocks/Vgcdrm/libvgcdrm_mock.a libUnitTestsCommon.a


LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../../src -L../HttpClient/src

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/libz.a
else
CURL_LINKAGE = -static -lcurl -lz
endif

ifdef NDS_BUILD_SYSTEM
LDFLAGS += -L$(CURL_PATH)/lib
LDFLAGS += -L$(ZLIB_PATH)
LIBS += $(ZLIB_PATH)/zlib.a
CURL_LINKAGE = -lcurl
endif

AllTests: $(OBJ_DIR)/UnitTests $(OBJ_DIR)/SystemCounterTests

UnitTestsCommon: $(OBJ_DIR)/libUnitTestsCommon.a

$(OBJ_DIR)/libUnitTestsCommon.a: $(TESTS_COMMON_OBJS)
	${AR} rcs $@ $(TESTS_COMMON_OBJS)

$(OBJ_DIR)/SystemCounterTests: $(COUNTER_OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(COUNTER_OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/UnitTests: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/gmock_all.o: ${GMOCK_DIR}/src/gmock-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GMOCK_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/libgmock.a: $(OBJ_DIR)/gtest_all.o $(OBJ_DIR)/gmock_all.o
	${AR} -rv $@ $?

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.deps $(OBJ_DIR)/*.a $(OBJ_DIR)/UnitTests $(OBJ_DIR)/SystemCounterTests

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: AllTests clean mostlyclean UnitTestsCommon

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
-include $(COUNTER_OBJS:.o=.deps)
