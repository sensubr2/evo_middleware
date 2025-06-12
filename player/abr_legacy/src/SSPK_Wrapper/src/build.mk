# This makefile is used by both the Fusion and regular ABR make systems.
# The build options are passed in differently for the two systems. Here's how they work:
# 
# Regular ABR system:
# * Includes build.opts file
# * This sets up the CFLAG_BUILD_OPTS* variables with the correct build options
# * Most compiler flags are added in this makefile
#
# Fusion make system:
# * Main ABR lib is built by the Fusion system
# * Delegates building SSPK & wrapper to the SSPK wrapper (non-Fusion style) makefile
# * The build options are set in COMPONENT_CC_DEFINES
# * The compiler flags are in LOCAL_PLATFORM_CPP_FLAGS
#

BUILD_OPTS ?= ../../../build.opts
OBJ_DIR ?= .

include src.mk
include $(BUILD_OPTS)

CFLAGS_NOWARNINGS=-DCURL_STATICLIB -DIS_$(ENDIAN)_ENDIAN -DMSPK_USING_STD_TEMPLATE_LIBS -fno-builtin -DNeedFunctioPrototypes=1
ifeq ( , $(filter -DNDEBUG, $(CFLAG_BUILD_OPTS_LIB)))
CFLAGS_NOWARNINGS += -g
endif
ifdef GCOV_INVOKED
CFLAG_BUILD_OPTS_LIB += --coverage
endif
CFLAGS=-Wall $(CFLAGS_NOWARNINGS) -Wshadow -Wpointer-arith

ABR_DIR?=$(CURDIR)/../..

COMPONENT_INCLUDE_PATHS :=
COMPONENT_INCLUDE_PATHS += $(ABR_DIR)/inc
COMPONENT_INCLUDE_PATHS += $(ABR_DIR)/src/inc
COMPONENT_INCLUDE_PATHS += $(ZLIB_DIR)/inc
COMPONENT_INCLUDE_PATHS += $(MSPK_ROOT)/Platform/inc
COMPONENT_INCLUDE_PATHS += $(MSPK_ROOT)/Platform/$(MSPK_PLATFORM)/inc
COMPONENT_INCLUDE_PATHS += $(MSPK_ROOT)/Platform/$(MSPK_PLATFORM)/PALimpl/inc
COMPONENT_INCLUDE_PATHS += $(MSPK_ROOT)/Platform/$(MSPK_PLATFORM)/DRMimpl/XDrm
COMPONENT_INCLUDE_PATHS += ../inc

AR_FLAGS?=rcs

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COMPONENT_C_FILES))

PK_LIBS_PATH=$(OBJ_DIR)/OBJ
PK_COMP_OBJS=$(shell find $(PK_LIBS_PATH)/Components -type f -name "*.o")
PK_PLAT_OBJS=$(shell find $(PK_LIBS_PATH)/Platform/$(MSPK_PLATFORM) -type f -name "*.o")

INCLUDES=-I${SSPK_HEADERS} $(patsubst %,-I%,$(COMPONENT_INCLUDE_PATHS))

$(OBJ_DIR)/libsspkwrapper.a: $(OBJS)  $(PK_COMP_OBJS) $(PK_PLAT_OBJS)
	$(AR) $(AR_FLAGS) $@ $(OBJS) $(PK_COMP_OBJS) $(PK_PLAT_OBJS)

# pull in dependency info for *existing* .o files
-include $(SRCS:.cpp=.deps)

# Destroy the library file - will force a relink during rebuild
mostlyclean:
	-rm -f $(OBJ_DIR)/libsspkwrapper.a

clean: mostlyclean
	-rm -f $(OBJ_DIR)/*.deps $(OBJS)

# compile and generate dependency info
$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) -c $< -o $@
	$(CXX) -MM $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) $< > $*.deps

