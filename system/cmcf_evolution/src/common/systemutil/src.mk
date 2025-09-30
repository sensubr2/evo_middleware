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
#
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

#------------- SOURCE FILES BELOW -------------#
ifeq ($(CMCF_INC_SYSTEMUTIL_SEM), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_cond.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_sem.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_dlist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_utility.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_CTX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_ctx.c
endif


ifeq ($(CMCF_INC_ZLIB), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_zlib_util.c
endif

ifeq ($(CMCF_INC_NSA), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_nsa.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_crc32.c
endif

ifeq ($(CMCF_INC_SYSTEM_LOCATOR), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_handle.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_HASH), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_hash.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_hash_md5.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/md5/md5.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_XML), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_xml.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/document.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/element.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/attr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/ixml.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/ixmlmembuf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/ixmlparser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/namedNodeMap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/node.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/ixml/src/nodeList.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_CJSON), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_json.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/cjson/src/cjson.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_TBX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_tbx.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_tbx_mempool.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_tbx_net.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_TBX_ALGO), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_systemutil_tbx_algo.c
endif


ifeq ($(CMCF_INC_ZLIB_ZIP_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/adler32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/compress.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/crc32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/deflate.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/gzio.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/inffast.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/inflate.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/inftrees.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/trees.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/uncompr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/unzip_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/zutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/minizip/ioapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/minizip/iofusion.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/minizip/unzip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/zlib/src/minizip/zip.c
endif

ifeq ($(CMCF_INC_XZ_ZIP_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_xz_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_crc32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_dec_lzma2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_dec_stream.c
else
ifeq ($(FEATURE_IBSI_SUPPORT), used)
ifeq ($(IBSI_DECOMPRESSION_TYPE_XZ), on)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/src/cmcf_xz_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_crc32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_dec_lzma2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/libcomponents/xz/xz_dec_stream.c
endif
endif
endif
#------------- TEST FILES BELOW -------------#

ifeq ($(ENABLE_CMCF_TEST), used)


ifeq ($(CMCF_INC_ZLIB), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/zlib_test.c
endif

ifeq ($(CMCF_INC_NSA), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/sysmtemutil_nsa_test.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_XML), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/systemxml_test.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_HASH), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/test_hash.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/test_main.c
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/systemutil/test/systemdlist_test.c
endif



endif
###################
# End of Makefile #
###################
