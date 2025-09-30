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
#  Author       :  Vinod Kumar Mishra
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

NDS_VIEWS_VOB_DIR:=/vobs

SRC_DIR=.
H_DIR=.

INC_DIRNAME:= ${H_DIR}
SRC_DIRNAME:= ../${SRC_DIR}

NF_INCLUDE_H_FILES :=	-I ${INC_DIRNAME}											\
	-I ${INC_DIRNAME}/nds															\
	-I ${INC_DIRNAME}/nds/slim														\
	-I ${INC_DIRNAME}/nds/ebl														\
	-I ${INC_DIRNAME}/eblsrc/include												\
	-I ${INC_DIRNAME}/eblsrc/private												\
	-I ${INC_DIRNAME}/eblsrc/private/x509cert										\
	-I ${INC_DIRNAME}/browserlib/src/slim 	\
	-I ${INC_DIRNAME}/browserlib/src/slim/slim 	\
	-I ${INC_DIRNAME}/browserlib/src/slim/module/target 	\
	-I ${INC_DIRNAME}/browserlib/src 	\
	-I ${INC_DIRNAME}/browserlib/src/package/slim 	\
	-I ${INC_DIRNAME}/browserlib/src/browserlib/common 	\
	-I ${INC_DIRNAME}/browserlib/src/package 	\
	-I ${INC_DIRNAME}/browserlib/merge/slim 	\
	-I ${INC_DIRNAME}/browserlib/merge/slim/slim 	\
	-I ${INC_DIRNAME}/browserlib/merge/slim/package/slim 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/js/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/js/src 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsexec/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsparser/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsparser-y/include	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsre/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsutil/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/jsb/jsbinding/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/niv/eventloop/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/base_headers/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/ccconfig_predefined/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/clib/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/coll/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/datetime/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/encode/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/global_env/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/global_vars_static/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/job/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/memory/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/peer/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/regexp/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/socket/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/source_string/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/string/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/tick/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/unicode/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/uri/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/log/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/job/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/socket/include 	\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/vocab/include 	\
	-I ${INC_DIRNAME}/browserlib/merge/slim/package/slim/slim/package/wave	\
	-I ${SRC_DIRNAME}/eblsrc/include												\
	-I ${SRC_DIRNAME}/eblsrc/private												\
	-I ${SRC_DIRNAME}/eblsrc/private/x509cert										\
	-I ${SRC_DIRNAME}/browserlib/src/slim 	\
	-I ${SRC_DIRNAME}/browserlib/src/slim/slim 	\
	-I ${SRC_DIRNAME}/browserlib/src/slim/module/target 	\
	-I ${SRC_DIRNAME}/browserlib/src 	\
	-I ${SRC_DIRNAME}/browserlib/src/package/slim 	\
	-I ${SRC_DIRNAME}/browserlib/src/package/svg 	\
	-I ${SRC_DIRNAME}/browserlib/src/browserlib/common 	\
	-I ${SRC_DIRNAME}/browserlib/src/package 	\
	-I ${SRC_DIRNAME}/browserlib/merge/slim 	\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/slim 	\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/package/slim 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/js/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/js/src 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/jsexec/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/jsparser/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/jsparser-y/include	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/jsre/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/js/jsutil/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/jsb/jsbinding/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/niv/eventloop/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/base_headers/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/ccconfig_predefined/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/clib/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/coll/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/datetime/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/encode/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/global_env/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/global_vars_static/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/job/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/memory/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/peer/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/regexp/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/socket/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/source_string/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/string/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/tick/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/unicode/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/uri/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/log/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/job/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/socket/include 	\
	-I ${SRC_DIRNAME}/browserlib/src/nf4libs/sii/vocab/include 	\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/package/slim/slim/package/wave