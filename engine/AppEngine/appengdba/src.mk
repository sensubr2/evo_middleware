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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

LOCAL_MSG:= "************ Common Source Files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=appengdba/src/dataprovider/eventdbaccess.c
COMPONENT_C_FILES+=appengdba/src/dataprovider/eventquery.c
COMPONENT_C_FILES+=appengdba/src/dataprovider/sidbaccess.c
COMPONENT_C_FILES+=appengdba/src/dataprovider/siquery.c
COMPONENT_C_FILES+=appengdba/src/system/enginit.c
COMPONENT_C_FILES+=appengdba/src/system/engmempool.c
COMPONENT_C_FILES+=appengdba/src/system/engtask.c
COMPONENT_C_FILES+=appengdba/src/util/apputil.c
COMPONENT_C_FILES+=appengdba/src/search/searchinit.c
COMPONENT_C_FILES+=appengdba/src/search/searchhistory.c
COMPONENT_C_FILES+=appengdba/src/search/appglbsearch.c
COMPONENT_C_FILES+=appengdba/src/search/autocompletesearch.c

###################
# End of Makefile #
###################

