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

COMPONENT_C_FILES := xsignupdb.c xsignup.c xpushutil.c xpushseq.c xpushfilter.c xpushevnfy.c
COMPONENT_C_FILES += xpushdef.c xpushbooker.c suppress.c cridres_cb.c manrec.c xpushsort.c xpushcrdfsm.c xpushoglue.c

ifneq (,$(filter $(NDS_BUILD_TYPE),debug))
COMPONENT_C_FILES += xpush_benchmark.c
else

ifneq (,$(filter $(NDS_BUILD_TYPE),debug_fld))
COMPONENT_C_FILES += xpush_benchmark.c
endif	

endif

ifneq (,$(filter $(NDS_BUILD_TYPE),release)) 
ifeq ($(FDT),on)
COMPONENT_C_FILES += xpush_benchmark.c
endif
endif 


###################
# End of Makefile #
###################
