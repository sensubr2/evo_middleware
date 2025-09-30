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

COMPONENT_C_FILES := 
COMPONENT_C_FILES += evo_pan.c pan_enums.c evo_panos.c corediag/corediag_api.c corediag/corediag_debug.c corediag/corediag_init.c corediag/corediag_internal.c corediag/corediag_list.c corediag/corediagtopanorama.c corediag/panoramatocorediag.c
COMPONENT_C_FILES += tr069_rpa_tables.c

###################
# End of Makefile #
###################
