
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
# Define directories for sub-components
LIBRARIES_DIR_ums:=common_middleware/ums/src/
LIBRARIES_OUTDIR_ums:=common_middleware/ums

LIBRARIES_DIR_ums_common:=common_middleware/ums/src/common
LIBRARIES_OUTDIR_ums_common:=common_middleware/ums/common

LIBRARIES_DIR_ums_cds:=common_middleware/ums/src/cds
LIBRARIES_OUTDIR_ums_cds:=common_middleware/ums/cds

LIBRARIES_DIR_ums_srs:=common_middleware/ums/src/srs
LIBRARIES_OUTDIR_ums_srs:=common_middleware/ums/srs

endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)

LIBRARIES_DIR_ums_common:=UMS/common
LIBRARIES_MAKEDIR_ums_common:=UMS/src/common
LIBRARIES_OUTDIR_ums_common:=UMS/common
LIBRARIES_INCDIR_ums_common:=UMS/src/common

LIBRARIES_DIR_ums_cds:=UMS/cds
LIBRARIES_MAKEDIR_ums_cds:=UMS/src/cds
LIBRARIES_OUTDIR_ums_cds:=UMS/cds
LIBRARIES_INCDIR_ums_cds:=UMS/src/cds/inc

LIBRARIES_DIR_ums_interface:=UMS/interface
LIBRARIES_MAKEDIR_ums_interface:=UMS/src/interface
LIBRARIES_OUTDIR_ums_interface:=UMS/interface
LIBRARIES_INCDIR_ums_interface:=UMS/src/interface/

LIBRARIES_DIR_ums_srs:=UMS/srs
LIBRARIES_MAKEDIR_ums_srs:=UMS/src/srs
LIBRARIES_OUTDIR_ums_srs:=UMS/srs
LIBRARIES_INCDIR_ums_srs:=UMS/src/srs/inc

endif