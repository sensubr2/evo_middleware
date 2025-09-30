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
	-I ${INC_DIRNAME}/browserlib/src/slim											\
	-I ${INC_DIRNAME}/browserlib/src/browserlib/common								\
	-I ${INC_DIRNAME}/browserlib/src/package/svg									\
	-I ${INC_DIRNAME}/browserlib/merge/slim/package/slim							\
	-I ${INC_DIRNAME}/browserlib/src												\
	-I ${INC_DIRNAME}/browserlib/src/package/slim									\
	-I ${INC_DIRNAME}/browserlib/merge/slim/slim									\
	-I ${INC_DIRNAME}/browserlib/merge/agw											\
	-I ${INC_DIRNAME}/browserlib/merge/slim/slim									\
	-I ${INC_DIRNAME}/browserlib/merge/slim/package/slim/slim/package/wave			\
	-I ${INC_DIRNAME}/eblsrc/include												\
	-I ${INC_DIRNAME}/eblsrc/private												\
	-I ${INC_DIRNAME}/eblsrc/private/x509cert										\
	-I ${SRC_DIRNAME}/browserlib/src/slim											\
	-I ${SRC_DIRNAME}/browserlib/src/browserlib/common								\
	-I ${SRC_DIRNAME}/browserlib/src/package/svg									\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/package/slim							\
	-I ${SRC_DIRNAME}/browserlib/src												\
	-I ${SRC_DIRNAME}/browserlib/src/package/slim									\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/slim									\
	-I ${SRC_DIRNAME}/browserlib/merge/agw											\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/slim									\
	-I ${SRC_DIRNAME}/browserlib/merge/slim/package/slim/slim/package/wave			\
	-I ${SRC_DIRNAME}/eblsrc/include												\
	-I ${SRC_DIRNAME}/eblsrc/private												\
	-I ${SRC_DIRNAME}/eblsrc/private/x509cert


