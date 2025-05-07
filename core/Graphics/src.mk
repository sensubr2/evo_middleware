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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling graphics component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
##############################################################################

# TODO: Rename WK_BROWSER_PROC to CLIENT_API_ONLY or something similar
ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),BROWSER_PROCESS QT_PROCESS CMAF_PROCESS NETFLIX_PROCESS COBALT_PROCESS),)
####### CLIENT PROCESS #################
include $(SOURCE_OFFSET)client_api/code/src.mk
####### END OF CLIENT PROCESS ##########

else

############# EVOLUTION PROCESS (REGULAR EPG) ############
COMPONENT_C_FILES+=$(SOURCE_OFFSET)graphics_version.c

ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)
include $(SOURCE_OFFSET)services/code/src.mk
ifeq ($(strip $(CI_BUILD)), on)
include $(SOURCE_OFFSET)client_api/code/src.mk
endif
endif

include $(SOURCE_OFFSET)davinci/code/src.mk
include $(SOURCE_OFFSET)legacy/code/src.mk
include $(SOURCE_OFFSET)subtitles_fingerprints/code/src.mk
ifeq ($(DRIVERS_API), cdi)
include $(SOURCE_OFFSET)cdi/code/src.mk
#### Mali OpenGL #######
ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
include $(SOURCE_OFFSET)3d/maliuiengine/mde_library/src.mk
include $(SOURCE_OFFSET)3d/dv3d/src.mk
include $(SOURCE_OFFSET)memman/code/src.mk
endif
############
endif
include $(SOURCE_OFFSET)fontengine/src.mk

ifeq ($(strip $(FEATURE_JPEG_IMAGE)), used)
include $(SOURCE_OFFSET)jpegAdaptor/code/src.mk
ifneq ($(strip $(PLATFORM_JPEG_SHARED_LIB)), used)
include $(SOURCE_OFFSET)libjpeg/code/src.mk
endif
endif

ifeq ($(strip $(FEATURE_PNGDECODE)), used)
ifneq ($(strip $(PLATFORM_PNG_SHARED_LIB)), used)
include $(SOURCE_OFFSET)libpng/code/src.mk
endif
endif

ifeq ($(strip $(FEATURE_ASYNC_IMAGE_DECODING)), used)
include $(SOURCE_OFFSET)worker_thread/src.mk
endif

include $(SOURCE_OFFSET)libgif/code/src.mk
include $(SOURCE_OFFSET)animationhost/code/src.mk

ifeq ($(strip $(FEATURE_DV3_IMAGE_LOGGER)), used)
include $(SOURCE_OFFSET)utils/src.mk
endif

############# END OF EVOLUTION PROCESS ############

endif

###################
# End of Makefile #
###################
