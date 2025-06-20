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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES := rnc_mqtt_interface.c
#coreMQTT
COMPONENT_C_FILES += libraries/standard/coreMQTT/source/core_mqtt.c
COMPONENT_C_FILES += libraries/standard/coreMQTT/source/core_mqtt_serializer.c
COMPONENT_C_FILES += libraries/standard/coreMQTT/source/core_mqtt_state.c

#posix
COMPONENT_C_FILES += platform/posix/transport/src/openssl_posix.c
COMPONENT_C_FILES += platform/posix/transport/src/sockets_posix.c
COMPONENT_C_FILES += platform/posix/clock_posix.c

#backoffAlgorithm
COMPONENT_C_FILES += libraries/standard/backoffAlgorithm/source/backoff_algorithm.c

#Evolution adaptation
COMPONENT_C_FILES += rnc_mqtt_evo.c

###################
# End of Makefile #
###################
