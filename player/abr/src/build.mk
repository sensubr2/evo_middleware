BUILD_OPTS ?= ../build/build.opts
OBJ_DIR ?= .

include src.mk
include $(BUILD_OPTS)
include ../src/depends.mk

CFLAGS_NOWARNINGS=-c -DCURL_STATICLIB -DIS_$(ENDIAN)_ENDIAN -fno-builtin -DNeedFunctioPrototypes=1
ifeq ( , $(filter -DNDEBUG, $(CFLAG_BUILD_OPTS_LIB)))
CFLAGS_NOWARNINGS += -g
endif

ifdef GCOV_INVOKED
CFLAG_BUILD_OPTS_LIB += --coverage
endif

CFLAGS=-Wall -Werror -Wno-deprecated-declarations $(CFLAGS_NOWARNINGS) -Wshadow -Wpointer-arith -Wconversion

# Path to Git Binary
GIT_BINARY := git
ifeq (,$(shell command -v $(GIT_BINARY) 2> /dev/null))
 # We want to run git, but it is not in the default path, try some other likely locations
 ifneq (,$(shell command -v /usr/cisco/bin/git 2> /dev/null))
  # Evo team report git in this location
  GIT_BINARY := /usr/cisco/bin/git
 else
  ifneq (,$(shell command -v /usr/local/bin/git 2> /dev/null))
   # ukcfbuild3 has it here
   GIT_BINARY := /usr/local/bin/git
  endif
 endif
endif

# Look for the current Git Commit Hash and the hash from the last build
ifneq (,$(shell command -v $(GIT_BINARY) 2> /dev/null))
DUMMYGIT := $(info Found git binary at: $(GIT_BINARY))
GIT_COMMIT_ID := $(shell $(GIT_BINARY) rev-parse HEAD 2> /dev/null || echo "")
GIT_LAST_COMMIT_ID := $(shell cat $(OBJ_DIR)/commit-id || echo "")
# if we have a git hash then use it in the compile steps
ifneq (,$(GIT_COMMIT_ID))
CFLAG_BUILD_OPTS_LIB += -DABR_VERSION_HASH=$(GIT_COMMIT_ID)
# Force immediate execution of this shell command
# Checks if the commit hash has changed since the last build and if so updates the version header, forcing any code that uses the header to be recompiled with the new hash
DUMMYCOMMIT := $(shell if [ "$(GIT_LAST_COMMIT_ID)" != "$(GIT_COMMIT_ID)" ]; then touch inc/AbrVersion.h; echo $(GIT_COMMIT_ID) > $(OBJ_DIR)/commit-id ; fi)
endif
else
DUMMYNOGIT := $(info Didn't find git binary at: $(GIT_BINARY))
endif

OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(COMPONENT_C_FILES))
INCLUDES=-I../inc -I./inc -I./SSPK_Wrapper/inc
LIBRARY_NAME ?= libabr.a
AR_FLAGS ?= rcs

# Some of the code that uses the BitstreamRandomAccessor won't compile with optimizations
# enabled on versions of GCC earlier than about 4.3 
GCCGTE43 := $(shell expr `$(CC) -dumpversion | cut -f1,2 -d.` \>= 4.3)
ifeq ($(GCCGTE43), 0)
NO_OPTIMIZATION_OBJS = $(filter %/SmoothTrickModeFilter.o %/TSPacket.o, $(OBJS))
else
# Some CI compilers detect missing declarations and fail the build, others fail to support this warning option
# Enabled with more recent GCC in the hope that we can detect errors before they get to CI and still let older compilers work
CFLAGS += -Wmissing-declarations
endif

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
