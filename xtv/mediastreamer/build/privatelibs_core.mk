#############################################################################
# Copyright (c) NDS Limited 2006
# 
# P R O P R I E T A R Y & C O N F I D E N T I A L
# 
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
##############################################################################
#
#  File Name    :  privatelibs_core.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file contains the core functionality associated with
#                  building private libraries.
#                  It is included at the end of all privatelibs.mk files.
#
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
##############################################################################
#  Symbols defined in this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  PRIVATELIBS_PREBUILT_LIBRARIES
#  PRIVATELIBS_SOURCE_LIBRARIES
##############################################################################
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_PRIVATELIBS
#  PROJECT_PREBUILT_LIBRARIES
#  PRIVATELIBS_MAKEDIR
#  COMPONENT_INHERITABLE_DEFINES        Defines that can be passed from a parent
#                                       component (lib or exe) to a sub library
#                                       linked only to that parent.
##############################################################################

# If a library is not in the source list, remove it from the pre-built
# list. The component has not listed this library, so we should not include
# the pre-built library to this process.
PRIVATELIBS_PREBUILT_LIBRARIES:=$(filter $(COMPONENT_PRIVATELIBS),$(PROJECT_PREBUILT_LIBRARIES))

# If a library is in the prebuilt list, remove it from the source list:
PRIVATELIBS_SOURCE_LIBRARIES:=$(filter-out $(PROJECT_PREBUILT_LIBRARIES),$(COMPONENT_PRIVATELIBS))

PRIVATELIBS_MAKEARGS := COMPONENT_INHERITABLE_DEFINES=$(COMPONENT_INHERITABLE_DEFINES)
PRIVATELIBS_MAKEARGS += $(foreach lib,$(PRIVATELIBS_SOURCE_LIBRARIES),PRIVATELIBS_OUTDIR_$(lib)=$(PRIVATELIBS_OUTDIR_$(lib)))

# MAKEFILES variable does not work in clearmake. This was previously necessary
# libraries.mk. To provide clearmake compatibility,
# the system must pass the PRIVATELIBS_OUTDIR_* variables explicitly in
# the rule for building privatelibs. The variable list is built in the
# preceding line and passed in the make command below.

.PHONY: all
all:: $(PRIVATELIBS_SOURCE_LIBRARIES)

.PHONY: $(PRIVATELIBS_SOURCE_LIBRARIES)
$(PRIVATELIBS_SOURCE_LIBRARIES):
	@echo "    *** Target Library = $@ ***"
	$(NDS_MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/$(PRIVATELIBS_MAKEDIR_$@) $(PRIVATELIBS_MAKEARGS) $(NDS_TARGET)

#########################
# END OF MAKEFILE
#########################
