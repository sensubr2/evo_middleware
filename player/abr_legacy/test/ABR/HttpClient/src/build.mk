BUILD_OPTS ?= ../../../build.opts
include $(BUILD_OPTS)

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DCURL_STATICLIB -DIS_$(ENDIAN)_ENDIAN $(CFLAG_BUILD_OPTS) $(LOCAL_PLATFORM_CPP_FLAGS)
SRCS=Store.cpp CircularBuffer.cpp CircularBufferMemoryPool.cpp MallocMemoryPool.cpp AsyncHandle.cpp DownloadHandles.cpp Easy.cpp FileContentDownload.cpp Globals.cpp HttpContentDownloadCurl.cpp Multi.cpp HttpContentDownloadNoProxy.cpp HttpCurlUtils.cpp HttpAsyncContentDownload.cpp ParallelTransferManager.cpp
OBJS = $(filter %.o, $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS)) $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRCS)))
INCLUDES=-I../../inc -I../../src/inc -Iinc -I../../curl-7.22.0/include
LDFLAGS=-L../src

ifeq ($(TARGET),mips)
INCLUDES += -I $(CURL_PATH)/include
endif

$(OBJ_DIR)/libhttpclient.a: $(OBJS)
	$(AR) rcs $@ $(OBJS)

# Do nothing for a basic mostlyclean
mostlyclean:
	-rm -f $(OBJ_DIR)/libhttpclient.a

clean: mostlyclean
	-rm -f $(OBJS)

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
