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

NF_INCLUDE_H_FILES :=	-I ${INC_DIRNAME}											\
	-I ${INC_DIRNAME}/nds															\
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
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/jsb/jsbinding/include					\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/ccconfig_predefined/include		\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/base_headers/include				\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/js/include							\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/clib/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/unicode/include					\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/encode/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/string/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/coll/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/regexp/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/tick/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/vocab/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsutil/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsparser_y/include					\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/uri/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/datetime/include					\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/peer/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/source_string/include				\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/memory/include						\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/global_vars_static/include			\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/sii/global_env/include					\
	-I ${INC_DIRNAME}/browserlib/src/nf4libs/js/jsexec/include						\
	-I ${INC_DIRNAME}/eblsrc/include												\
	-I ${INC_DIRNAME}/eblsrc/private												\
	-I ${INC_DIRNAME}/eblsrc/private/x509cert


