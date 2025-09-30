LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)

LOCAL_SRC_FILES += \
	SHMServerImpl.cpp \
	SHMClientImpl.cpp \
	ashmem_wrapper.cpp

LOCAL_SHARED_LIBRARIES += \
	libbinder \
	libcutils \
	libutils \
	liblog

LOCAL_MODULE := libnativeashmem
LOCAL_MODULE_TAGS := optional
LOCAL_CFLAGS := -D__DEBUG=1

include $(BUILD_SHARED_LIBRARY)

##############################################################################

include $(CLEAR_VARS)

LOCAL_SRC_FILES := example-client.cpp

LOCAL_SHARED_LIBRARIES += \
	libnativeashmem \
	libbinder \
	libcutils \
	libutils \
	liblog

LOCAL_MODULE:= exampleclient
LOCAL_MODULE_TAGS := optional

include $(BUILD_EXECUTABLE)

##############################################################################
include $(CLEAR_VARS)

LOCAL_SRC_FILES := example-server.cpp

LOCAL_SHARED_LIBRARIES += \
	libnativeashmem \
	libbinder \
	libcutils \
	libutils \
	liblog

LOCAL_MODULE:= exampleserver
LOCAL_MODULE_TAGS := optional

include $(BUILD_EXECUTABLE)

##############################################################################

include $(CLEAR_VARS)

LOCAL_SRC_FILES := example-client2.cpp

LOCAL_SHARED_LIBRARIES += \
	libnativeashmem \
	libbinder \
	libcutils \
	libutils \
	liblog

LOCAL_MODULE:= exampleclient2
LOCAL_MODULE_TAGS := optional

include $(BUILD_EXECUTABLE)
