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
#  Description  :  builder of RMF Server library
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

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := panorama_zon

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../../pan_build_options.mk

NDS_CODE_ORIGIN=TI

include ../../gen/common_defs.mk


#*********************************************************
# List of make config flags
#*********************************************************

COMPONENT_C_FILES:=pan_enums.c tr069_rpa_tables.c tm_dcf_cfg.c zon_port_mapping.c

.PHONY: pan_enums.c tr069_rpa_tables.c

tr069_rpa_tables.c pan_enums.c:: $(NDS_ROOT)/../thulium-gen/thulium-gen.py zon_mw_full.tag ZON_DM.xml 
	$(NDS_ROOT)/python/bin/python $(NDS_ROOT)/../thulium-gen/thulium-gen.py -x ../../dm/fusion -o . -t zon_mw_full.tag
	mv -f ./ZON_DM.csv $(NDS_ROOT)/../inc/config/dynamic_dm.csv


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


