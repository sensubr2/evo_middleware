#############################################################################
#  Copyright (c) 2007  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  build_options.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the component $(NDS_PROJECT) build_option.mk.
#
#                  This is the local component version.
#
##############################################################################
#
#  Modification History
#  --------------------
##############################################################################

# Set component build types

# examples
# NDS_BUILD_TYPE_diag=debug
# NDS_BUILD_TYPE_memman=debug

# Set different options for different components
# Some of these options were set in
# $(NDS_ROOT)/projectsa/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because thet could have
# impacts on the component makefile

# examples
# NDS_GCOV_diag=YES
# NDS_LINT_sim=YES

# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk

