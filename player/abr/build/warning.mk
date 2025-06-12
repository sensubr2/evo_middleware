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
#  File Name    :  warning.mk
#  Type of file :  makefile
#  Description  :  Function to display a warning
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $ $Author: keithharper $ $Date: 2005/09/28 11:24:50 $
#
##############################################################################

LOCAL_HR:=----------------------------------------------------------------------

##############################################################################
# KHarper
# Function used to raise a set of warning messages, surrounded by lines of dashes.
#
# Usage: 
#   L1:="First message"
#   ...
#   LN:="Last message"
#   $(call WARNING, L1 L2 etc LN)
# 
# Example of output:
#   ---------------------
#   Message 1
#   ...
#   Message N
#   ---------------------
#
##############################################################################

ifneq ($(NDS_NOWAR), YES)
  WARNING =  $(warning $(LOCAL_HR))
  WARNING+=  $(warning WARNING!)
  WARNING+=  $(foreach var,$(1),$(warning $($(var))))
  WARNING+=  $(warning $(LOCAL_HR))
else
  WARNING =
endif
