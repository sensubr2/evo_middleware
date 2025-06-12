#####################################################################
# This file is used to share information that are
# necessary at link time but only depend on this library
# This file is mainly to store information on a component
# dynamic sublibraries or C++ libraries
#
# This file must be stored in the main library directory (not in 
# with sublibraries)
#####################################################################

# Store here the name of the library
# It must be the same as COMPONENT_NAME in the makefile
# eg: LOCAL_COMPONENT_LIBRARY := systemutil
LOCAL_COMPONENT_LIBRARY:=avcu_server

# Set NDS_LINK_TYPE_lib := shared if the library itself shall be dynamically built and linked
# eg: NDS_LINK_TYPE_systemutil := shared

# List here all sublibraries which shall be dynamically built and linked
# Make sure that their LIBRARIES_DIR_<sublib> is set in the libraries.mk file
# LIBRARIES_MAKEDIR_<sublib> which is deprecated will NOT work.
# eg: LOCAL_COMPONENT_SHARED_SUBLIBS := systemutil_rbtree
LOCAL_COMPONENT_SHARED_SUBLIBS := 

# List here all PREBUILT sublibraries which shall be dynamically linked
# They must be given with their absolute path
# eg: LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS := $(NDS_ROOT)/components/$(LIBRARIES_DIR_systemutil)/prebuilt/libsublib.so
ifneq ($(LINK_TYPE), static)
FFMPEG_OUTPUT_DIR:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(LOCAL_COMPONENT_LIBRARY))/components/misc_libraries/avcu/src/server/ffmpeg_libs
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS :=$(FFMPEG_OUTPUT_DIR)/libavcore/libavcore.so
endif
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS +=$(FFMPEG_OUTPUT_DIR)/libavutil/libavutil.so
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS +=$(FFMPEG_OUTPUT_DIR)/libavformat/libavformat.so
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS +=$(FFMPEG_OUTPUT_DIR)/libavcodec/libavcodec.so
endif
# If any of the component sublibrary is a C++ library set the NDS_USE_CPP=YES flag
# NDS_USE_CPP:=YES


#####################################################################
# DO NOT EDIT AFTER THIS LINE
#####################################################################
ifeq (YES, $(CALL_FROM_PROCESS))
  -include $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(LOCAL_COMPONENT_LIBRARY))/libraries.mk
endif

$(foreach sublib, $(LOCAL_COMPONENT_SHARED_SUBLIBS), $(eval NDS_BUILD_TYPE_$(sublib)?=$(NDS_BUILD_TYPE_$(LOCAL_COMPONENT_LIBRARY))))

COMPONENT_SHARED_SUBLIBS += $(LOCAL_COMPONENT_SHARED_SUBLIBS)
COMPONENT_PREBUILT_SHARED_SUBLIBS += $(LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS)
