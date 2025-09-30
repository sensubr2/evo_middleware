#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#             
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################
#             
#  Modification History
#  --------------------
#
#
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

ifeq "$(PLATFORM_IDENTIFIER)" ""
$(warning TBD: PLATFORM_IDENTIFIER required - mod required to platform.mk)
endif

PRODUCT_IDENTIFIER:=
$(warning TBD: PRODUCT_IDENTIFIER required - mod required to project makefile)

PROJECT_IDENTIFIER:=
$(warning TBD: PROJECT_IDENTIFIER required - mod required to project makefile)

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=

###################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
###################################################################

LOCAL_COMPONENTS:=
#LOCAL_COMPONENTS+=misc_libraries/httpserver/test/BasicTesting
LOCAL_COMPONENTS+=misc_libraries/httpserver/test
LOCAL_COMPONENTS+=misc_libraries/httpserver/mock

##################################################################
#
# Project-specific defines.
#
##################################################################

PROJECT_DEFINES+=HTTPSERVER_DEBUG          # Enable httpserver debug
#PROJECT_DEFINES+=LIGHTTPD_MEMMAN_DEBUG        # Enable lighttpd memory debugging
#PROJECT_DEFINES+= MEMMAN_MONITOR_SIZE_FILTER   # Enable memory leak testing
#PROJECT_DEFINES+= MEMMAN_EXTENDED_CHECK   # Enable memory leak testing
#PROJECT_DEFINES+= MEMMAN_DUMP_FULL_ONCE   # Enable memory leak testing
#PROJECT_DEFINES+= MEMMAN_FORCE_ALLOC_DEBUG   # Enable memory leak testing
#PROJECT_DEFINES+= MEMMAN_PAINT_MEMORY   # Enable memory leak testing
#PROJECT_DEFINES+=SYSTEMUTIL_THR_STACK_PROFILING # Enable stack profiling
PROJECT_DEFINES+= HTTP_TEST   # Do not core when doing HTTP_ASSERT
#PROJECT_DEFINES+= HTTPSERVER_TEST   # Do not core when doing HTTP_ASSERT
PROJECT_DEFINES+= HTTP_ENABLE_LIBCURL_LOGS # Enable the log of the libcurl.
PROJECT_DEFINES+= HTTP_DISABLE_SAC_FUNCTIONALITY   # Disable SAC Functionality.
PROJECT_DEFINES+= HTTP_AUTHORIZE_PDL_WITH_OTHER_DIGEST_ALGO  # BSKYB PDL forbids all algorithms that are different from NDS_DIGEST.

##################################################################
#
# NDS specific define overrides.
#
##################################################################

#override NDS_DEFINES:=


##################################################################
# Include the core fusion2 project functionality.
##################################################################
-include $(NDS_ROOT)/projects/fusion2/makefile

##################################################################
# Epilogue
##################################################################

-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk

##################################################################
# End of File.
##################################################################


