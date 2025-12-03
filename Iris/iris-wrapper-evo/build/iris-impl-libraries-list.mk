#############################################################################
#  Copyright (c) 2022  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Sets 'COMPONENT_SOURCE_LIBRARIES' to the list of modules/
#                  sub-libraries to build when building this component.
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                               Description
#  ----                               -----------
#  COMPONENT_SOURCE_LIBRARIES         Set to the list of sub-libraries to build.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                               Description
#  ----                               -----------
#
##############################################################################

#************************************************************************
# List of all sub-libraries/modules in IRIS-IMPL component
#************************************************************************
COMPONENT_SOURCE_LIBRARIES := iris-impl-utils
COMPONENT_SOURCE_LIBRARIES += iris-impl-api
COMPONENT_SOURCE_LIBRARIES += iris-mpl-live
COMPONENT_SOURCE_LIBRARIES += iris-mpl-baseinfra

COMPONENT_SOURCE_LIBRARIES += iris-mpl-data

COMPONENT_SOURCE_LIBRARIES += iris-mpl-event

# To provide stub for iris-impl internal API
COMPONENT_SOURCE_LIBRARIES += iris-mpl-internal-api-stub

ifeq ($(strip $(IRIS_IP_SUPPORT)), used)
COMPONENT_SOURCE_LIBRARIES += iris-mpl-ip
endif

ifeq ($(strip $(IRIS_TEST_FRAMEWORK_INC_PRESENT)), true)
# If iris-test-framework header is present in IRIS library release, then
# we enable 'iris-test-framework' which will provide implementation of
# the required APIs in iris-test-framework header.
COMPONENT_SOURCE_LIBRARIES += iris-test-framework
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

# Print the list to allow debugging in case of issues when changing configuration
$(warning INFO: COMPONENT_SOURCE_LIBRARIES is '$(COMPONENT_SOURCE_LIBRARIES)')
