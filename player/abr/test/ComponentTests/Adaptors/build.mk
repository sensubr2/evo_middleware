BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
include ../../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -rdynamic -DIS_$(ENDIAN)_ENDIAN $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS) -fno-rtti -DGTEST_HAS_RTTI=0 -fexceptions

SRCS= UrlBuilderAdaptor.cpp

INCLUDE_PATHS = \
	../../../src/inc \
	../../../inc \

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))
LIBRARY_NAME ?= libcomponenttestadaptors.a
AR_FLAGS ?= rcs
LIBS=../../../src/libabr.a

LIBS := $(patsubst %, $(OBJ_DIR)/%, $(LIBS))

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
# Some CI compilers detect missing declarations and fail the build, others fail to support this warning option
# Enabled with more recent GCC in the hope that we can detect errors before they get to CI and still let older compilers work
CFLAGS += -Wmissing-declarations

$(OBJ_DIR)/$(LIBRARY_NAME): $(OBJS)
	$(AR) $(AR_FLAGS) $@ $(OBJS)

# mostlyclean does the work in this instance
mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps $(OBJ_DIR)/$(LIBRARY_NAME) $(OBJ_DIR)/*.gcda $(OBJ_DIR)/*.gcno

clean: mostlyclean

$(NO_OPTIMIZATION_OBJS) : $(OBJ_DIR)/%.o : %.cpp
	$(CXX) $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) $(INCLUDES) -c $< -o $@
	$(CXX) -MT '$@' -MM $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) $(INCLUDES) $< > $(OBJ_DIR)/$*.deps
	@$(call reformatDeps,$(OBJ_DIR)/$*.deps)

# compile and generate dependency info
$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDepsLib)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)