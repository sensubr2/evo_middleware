BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
include ../../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(CFLAG_BUILD_OPTS) $(LOCAL_PLATFORM_CPP_FLAGS)
SRCS=Store.cpp CircularBuffer.cpp CircularBufferMemoryPool.cpp MallocMemoryPool.cpp AsyncHandle.cpp Easy.cpp Globals.cpp Multi.cpp HttpCurlUtils.cpp HttpAsyncContentDownload.cpp HttpAsyncContentDownloadNoProxy.cpp ParallelTransferManager.cpp
OBJS = $(filter %.o, $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS)) $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRCS)))
INCLUDES=-I../../../inc -I../../../src/inc -Iinc 
LDFLAGS=-L../src

ifneq (,$(LIBS_OBJ_DIR))
CURL_INCLUDE_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --cflags)
INCLUDES+=-DCURL_STATICLIB $(CURL_INCLUDE_OPTS)
else
INCLUDES+=-DCURL_STATICLIB -I$(CURL_PATH)/include
endif

# On versions of GCC > 4.6, unused but set variables trigger a warning, which
# we are then turning into an error. Curl has such a variable, but since it
# is 3rd party code we will ignore it...
# On versions of GCC < 4.3, -Wno-unused-but-set-variable is unsupported and errors out
GCCGTE43 := $(shell expr `$(CXX) -dumpversion | cut -f1,2 -d.` \>= 4.3)
ifneq ($(GCCGTE43), 0)
CFLAGS+=-Wno-unused-but-set-variable
endif

$(OBJ_DIR)/libhttpclient.a: $(OBJS)
	$(AR) rcs $@ $(OBJS)

# Do nothing for a basic mostlyclean
mostlyclean:
	-rm -f $(OBJ_DIR)/libhttpclient.a

clean: mostlyclean
	-rm -f $(OBJS) $(OBJ_DIR)/*.deps

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDeps)

$(OBJ_DIR)/%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(createDepsCC)

.PHONY: clean mostlyclean

# pull in dependency info for *existing* .o files
# do this after the real targets are created so the extra targets here are ignored
-include $(OBJS:.o=.deps)
