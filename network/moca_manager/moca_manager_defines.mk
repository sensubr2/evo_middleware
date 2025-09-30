#############################################################################
#  Copyright (c) 2005  : CISCO Video Tech (P) Ltd.
#  #
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#  #
#  The copyright of this document is vested in NDS Ltd. without
#  #  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
#  ##############################################################################
#
##  File Name    :  moca_manager_defines.mk
#  Version      :
#  #  Type of file :  makefile
#  Project      :
#  #  Description  :  
#
###############################################################################
#*********************************************************
# Compiler defines for this component
#*********************************************************



ifdef NUM_MOCA_EVENT_HANDLERS
COMPONENT_CC_DEFINES+=NUM_MOCA_EVENT_HANDLERS=$(NUM_MOCA_EVENT_HANDLERS)
endif

ifdef PLATFORM_MOCA_INSTANCE_0_INTERFACE_NAME
COMPONENT_CC_DEFINES+=MOCA_INSTANCE_0_INTERFACE_NAME=$(PLATFORM_MOCA_INSTANCE_0_INTERFACE_NAME)
endif
###################
# End of Makefile #
###################
