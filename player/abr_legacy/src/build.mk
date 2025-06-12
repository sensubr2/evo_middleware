BUILD_OPTS ?= ../../build.opts
OBJ_DIR ?= .

include src.mk
include $(BUILD_OPTS)

CFLAGS_NOWARNINGS=-c -DCURL_STATICLIB -DIS_$(ENDIAN)_ENDIAN -fno-builtin -DNeedFunctioPrototypes=1
ifeq ( , $(filter -DNDEBUG, $(CFLAG_BUILD_OPTS_LIB)))
CFLAGS_NOWARNINGS += -g
endif

ifdef GCOV_INVOKED
CFLAG_BUILD_OPTS_LIB += --coverage
endif

CFLAGS=-Wall $(CFLAGS_NOWARNINGS) -Wshadow -Wpointer-arith 

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COMPONENT_C_FILES))
INCLUDES=-I../inc -I./inc -I../../SSPK_Wrapper/inc
LIBRARY_NAME ?= libabr_legacy.a
AR_FLAGS ?= rcs

# Some of the code that uses the BitstreamRandomAccessor won't compile with optimizations
# enabled on versions of GCC earlier than about 4.3 
GCCGTE43 := $(shell expr `$(CC) -dumpversion | cut -f1,2 -d.` \>= 4.3)
ifeq ($(GCCGTE43), 0)
NO_OPTIMIZATION_OBJS = $(filter %/SmoothTrickModeFilter.o %/TSPacket.o, $(OBJS))
endif

# If UrlBuilder is going to be overridden by users of this library then it must be compiled with RTTI enabled. 
# An example of this would be our UnitTests which define a TestUrlBuilder class inheriting from UrlBuilder.
FORCE_RTTI_OBJS = $(filter %/SegmentParserBase.o %/BufferReceiver.o %/BufferDeliverer.o %/DownloadReceiver.o  %/SubtitleSegmentParser.o %/TSSegmentParser.o %/UrlBuilder.o %/AssetDetail.o, $(OBJS))

$(OBJ_DIR)/$(LIBRARY_NAME): $(OBJS)
	$(AR) $(AR_FLAGS) $@ $(OBJS)

# pull in dependency info for *existing* .o files
-include $(OBJS:.o=.deps)

# mostlyclean does the work in this instance
mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps $(OBJ_DIR)/$(LIBRARY_NAME) $(OBJ_DIR)/*.gcda $(OBJ_DIR)/*.gcno

clean: mostlyclean

$(OBJ_DIR)/pugixml.o: pugixml.cpp
	$(CXX) $(filter-out --coverage,$(CFLAG_BUILD_OPTS_LIB)) $(CFLAGS_NOWARNINGS) $(INCLUDES) -c $< -o $@

$(NO_OPTIMIZATION_OBJS) : $(OBJ_DIR)/%.o : %.cpp
	$(CXX) $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) $(INCLUDES) -c $< -o $@
	$(CXX) -MM $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) $(INCLUDES) $< > $(OBJ_DIR)/$*.deps

$(FORCE_RTTI_OBJS) : $(OBJ_DIR)/%.o : %.cpp
	$(CXX) $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) -frtti $(INCLUDES) -c $< -o $@
	$(CXX) -MM $(patsubst -O%, -O1, $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS)) $(INCLUDES) $< > $(OBJ_DIR)/$*.deps

# compile and generate dependency info
$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) -c $< -o $@
	$(CXX) -MM $(CFLAG_BUILD_OPTS_LIB) $(CFLAGS) $(INCLUDES) $< > $(OBJ_DIR)/$*.deps
