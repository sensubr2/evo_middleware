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
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile atm component C
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

COMPONENT_NAME := atmlib
NDS_CODE_ORIGIN=TI
COMPONENT_CC_DEFINES := 


ifdef SUBCOMP
	COMPONENT_SOURCE_LIBRARIES :=  $(SUBCOMP)
else
	#Take all libraries if (Dynaminc) or (TMS && PROFILE_BASED_ADDRESSING) profiles are defined. Otherwise take atm_wrapper only
	COMPONENT_SOURCE_LIBRARIES :=  atm_wrapper
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mgr
	COMPONENT_SOURCE_LIBRARIES +=  carman
	COMPONENT_SOURCE_LIBRARIES +=  campman
	COMPONENT_SOURCE_LIBRARIES +=  dpe
	COMPONENT_SOURCE_LIBRARIES +=  dpg
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_profile_storage
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_profile_message
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_blacklist_message
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_ca_data
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_cat
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_content
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_disk_man
	COMPONENT_SOURCE_LIBRARIES +=  atmlib_mpl_report

	ifneq (FUSION_DYNAMIC_TSA_SUPPORTED ,$(filter FUSION_DYNAMIC_TSA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
		ifneq (FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED ,$(filter FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
			#Take only Wrapper
			COMPONENT_SOURCE_LIBRARIES :=  atm_wrapper
		else
			ifneq (TARGETED_MESSAGING_SERVICE_PROFILE_BASED_ADDRESSING ,$(filter TARGETED_MESSAGING_SERVICE_PROFILE_BASED_ADDRESSING, $(FUSION_PROFILE_DEFINES)))  
				#Take only Wrapper
				COMPONENT_SOURCE_LIBRARIES :=  atm_wrapper
			endif
		endif
	endif 
	
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/information_services/atm/inc/dependencies.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
