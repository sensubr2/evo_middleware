#########################################################################################################################################
# This file is used to share information that are necessary at link time but only depend on this component
# 
# The can be two reasons for using this file:
# 1. to store information about a component dynamic sublibraries or C++ libraries
# 2. to include functionality provided by manufacturer pre-built shared library and needed by the component
#
# This file must be stored in the main component directory (not in with sublibraries)
#########################################################################################################################################


#****************************************************************************************************************************************
# FOR IMPLEMENTING OPTION 1, PLEASE COPY THE FOLLOWING SCTION:
#****************************************************************************************************************************************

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
LOCAL_COMPONENT_PREBUILT_SHARED_SUBLIBS :=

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

#****************************************************************************************************************************************
# END OF CHANGES FOR OPTION 1
#****************************************************************************************************************************************



#****************************************************************************************************************************************
# FOR IMPLEMENTING OPTION 2, PLEASE COPY THE FOLLOWING SCTION:
#****************************************************************************************************************************************

# copy the following line for each manufacturer helper you want to use its functionality
include $(NDS_ROOT)/projects/fusion2/helper_libraries/shared_helper_options/<manufacturer spec library name>.mk

#****************************************************************************************************************************************
# END OF CHANGES FOR OPTION 2
#****************************************************************************************************************************************
