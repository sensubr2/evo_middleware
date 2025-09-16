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
#  File Name    :  host.mk
#  Version      :  
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script for defining host-specific build features.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: jerrardm $$Date: 2005/10/21 14:54:05 $
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                         Description
#  ----                         -----------
#
##############################################################################

##################################################################
# The path seperator for paths sent into javac is host-specific.
# : is the linux seperator. This is used in the class path
# variable passed into javac.
##################################################################

HOST_PATH_SEPARATOR:= ;