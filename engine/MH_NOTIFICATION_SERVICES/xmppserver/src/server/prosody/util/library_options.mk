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
LOCAL_COMPONENT_LIBRARY:=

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


COMPONENT_PROSODY_UTIL_OUTDIR := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/$(LIBRARY_DYN_OUTDIR_$(COMPONENT_NAME))/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS :=
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS += $(COMPONENT_PROSODY_UTIL_OUTDIR)/icu-$(NDS_PLATFORM)/lib/libicudata.so
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS += $(COMPONENT_PROSODY_UTIL_OUTDIR)/icu-$(NDS_PLATFORM)/lib/libicuuc.so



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
