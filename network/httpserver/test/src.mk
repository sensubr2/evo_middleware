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
#  Description  :  Script to define C source files for compiling GUIDE
#                  component library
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

COMPONENT_C_FILES:= 

COMPONENT_C_FILES += test_httpserver_cu.c

#Stubs for VGC
COMPONENT_C_FILES += vgc/vgc_stub.c

#Mongoose backward compatibility
COMPONENT_C_FILES += mongoose/test_mongoose_httpserver_API_cu.c
COMPONENT_C_FILES += mongoose/test_mongoose_httpserver_API.c

#Common tests
COMPONENT_C_FILES += common/test_common_httpserver_API_cu.c
COMPONENT_C_FILES += common/test_common_httpserver_API.c

#Nominal tests
COMPONENT_C_FILES += nominal/test_nominal_httpserver_API_cu.c
COMPONENT_C_FILES += nominal/test_nominal_httpserver_API_Core_tests.c
#COMPONENT_C_FILES += nominal/test_nominal_httpserver_API_Digest.c

#Digest tests
COMPONENT_C_FILES += digest/test_digest_httpserver_API_cu.c
COMPONENT_C_FILES += digest/test_digest_httpserver_API.c

#Download tests
COMPONENT_C_FILES += download/test_download_httpserver_API_cu.c
COMPONENT_C_FILES += download/test_download_httpserver_API.c

#Parallel Download tests
COMPONENT_C_FILES += parallel_download/test_parallel_download_httpserver_API_cu.c
COMPONENT_C_FILES += parallel_download/test_parallel_download_httpserver_API.c

#Get Socket tests
COMPONENT_C_FILES += getsocket/test_getsocket_httpserver_API_cu.c
COMPONENT_C_FILES += getsocket/test_getsocket_httpserver_API.c

#Security tests
COMPONENT_C_FILES += security/test_security_httpserver_API_cu.c
COMPONENT_C_FILES += security/test_security_httpserver_API.c

#Alias tests
COMPONENT_C_FILES += alias/test_alias_httpserver_API_cu.c
COMPONENT_C_FILES += alias/test_alias_httpserver_API.c

#IPV6 tests
COMPONENT_C_FILES += ipv6/test_ipv6_httpserver_API_cu.c
COMPONENT_C_FILES += ipv6/test_ipv6_httpserver_API.c

###################
# End of Makefile #
###################

