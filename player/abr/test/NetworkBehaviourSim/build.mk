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
SRCS += SimMain.cpp
SRCS += SimEvents.cpp
SRCS += SimOptions.cpp
SRCS += SimOptionsParser.cpp
SRCS += SimOptionsReport.cpp
SRCS += SimSetupTest.cpp
SRCS += SimTestLogger.cpp
SRCS += SimMultiSessionTests.cpp
SRCS += SimTests.cpp

GMOCK_DIR=../../libs/gmock/googlemock-release-1.7.0
GTEST_DIR=../../libs/gmock/googletest-release-1.7.0
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))

INCLUDE_PATHS= \
	../../inc \
	../../src/inc \
	${GTEST_DIR}/include \
	${GMOCK_DIR}/include \
	../UnitTests \
	.

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LIBS=../../src/libabr.a libgmock.a ../UnitTests/libUnitTestsCommon.a

LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

LDFLAGS=-L../../src

$(OBJ_DIR)/NetworkBehaviourSim: $(OBJS) $(LIBS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS) -lpthread -lrt $(CFLAG_LD_OPTS)

$(OBJ_DIR)/gtest_all.o: ${GTEST_DIR}/src/gtest-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GTEST_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/gmock_all.o: ${GMOCK_DIR}/src/gmock-all.cc
	${CXX} $(CFLAG_BUILD_OPTS) -I${GTEST_DIR}/include -I${GMOCK_DIR} -I${GMOCK_DIR}/include -I${GMOCK_DIR} -pthread -c $< -o $@

$(OBJ_DIR)/libgmock.a: $(OBJ_DIR)/gtest_all.o $(OBJ_DIR)/gmock_all.o
	${AR} -rv $@ $?

mostlyclean:
	-rm -f $(OBJ_DIR)/*.o $(OBJ_DIR)/*.deps $(OBJ_DIR)/*.a $(OBJ_DIR)/NetworkBehaviourSim

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
-include $(COUNTER_OBJS:.o=.deps)
