#############################################################################
#  Copyright (c) Synamedia Limited 2023
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this code and related documentation together with
#  any other associated intellectual property rights are vested in
#  Synamedia Limited and may not be used except in accordance with the terms
#  of the licence that you have entered into with Synamedia Limited.
#  Use of this material without an express license from Synamedia Limited
#  shall be an infringement of copyright and any other intellectual
#  property rights that may be incorporated with this material.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :  Initial Version
#  Author       :  Sasikumar M
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling cloud logger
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################
ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),CLOUD_LOGGER_PROCESS),)
include $(SOURCE_LOCATION)/code/Server/src.mk
else
include $(SOURCE_LOCATION)/code/Client/src.mk

endif

#####################
## End of Makefile ##
#####################
