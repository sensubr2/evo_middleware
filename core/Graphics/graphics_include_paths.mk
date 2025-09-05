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
#  File Name    :  graphics_defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  
#
##############################################################################

# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
ifeq ($(DRIVERS_API), cdi)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
endif

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/intramoduleinc

# Include paths for MULTIPROCESS SERVICES FEATURE
#*********************************************************
ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)
ifeq ($(strip $(CI_BUILD)), on)
LIBRARIES_INCDIR_ipc_fw:=ipc_fw/ipcutil/inc
LIBRARIES_INCDIR_ipc:=ipc_fw/ipc/inc
LIBRARIES_INCDIR_process_config:=Processes/config
endif

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/client_api/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/client_api/code
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/services/include

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/ipc_client/include
endif

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)



#Zlib library has been moved to Common Utils
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_zlib)

ifeq ($(strip $(DRIVERS_API)), cdi)
ifeq ($(strip $(FEATURE_POWER_MANAGER)), shutdown)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_power_mgr)
endif
ifeq ($(strip $(FEATURE_POWER_MANAGER)), suspend)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_power_mgr)
endif
endif

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
ifeq ($(strip $(FEATURE_SHIM_2_0)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/davinci/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/legacy/include

#safec include files
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include


COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libgif/include

ifeq ($(strip $(FEATURE_ANIMAGIK)), used)
ifeq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_animagik)/v3_0/include
else
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_animagik)/v2_0/include
endif
else
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_animagik)/v2_0/include
endif

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/include

ifeq ($(strip $(FEATURE_PANORAMAV7_FONT)),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v7.0/fontfusion/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v7.0/LLManager/hdr
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v7.0/otf/hdr
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/code
endif

ifeq ($(strip $(FEATURE_PANORAMA_FONT)),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v5.5/fontfusion/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v5.5/LLManager/hdr
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/3rdparty/v5.5/otf/hdr
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/panorama/code
endif

ifeq ($(strip $(FEATURE_MONOTYPE_FONT)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/wtle/3rdparty/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/wtle/3rdparty/port
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/wtle/code
endif

ifeq ($(strip $(FEATURE_SCHIMA_COMPLEXSCRIPT_FONT)),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/harfbuzz/3rdparty/src
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/harfbuzz/3rdparty/src/hb-ucdn
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/code
endif

ifeq ($(strip $(FEATURE_SCHIMA_SIMPLESCRIPT_FONT)),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/autofit
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/base
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/bzip2
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/cache
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/gxvalid
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/gzip
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/pcf
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/pfr
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/psaux
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/pshinter
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/psnames
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/lzw
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/raster
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/sfnt
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/smooth
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/tools
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/truetype
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/cff
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/type1
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/type42
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/code/winfonts
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/include/freetype
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/include/freetype/config
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/include/freetype/internal
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/schima/freetype/3rdparty/include/freetype/internal/services
endif

ifeq ($(strip $(FEATURE_FONT_FUSION_FONT)),used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/fontfusn/3rdparty/include
endif
ifeq ($(strip $(FEATURE_BORAZONE_FONT)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/borazone/3rdparty/include
endif
ifeq ($(strip $(FEATURE_SINOTYPE_FONT)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/fontengine/sinofont/3rdparty/include
endif
ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq ($(strip $(PLATFORM_PNG_SHARED_LIB)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png
ifeq ($(strip $(USE_PRECOMPILED_LIBPNG)), YES)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png/include
endif
else
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libpng/include
endif

ifeq ($(strip $(PLATFORM_ZLIB_SHARED_LIB)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib
endif

#For Shared Library. Path is given so that header file from open source will be included.
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/jpegAdaptor/include
ifeq ($(strip $(PLATFORM_JPEG_SHARED_LIB)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo
else
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libjpeg/include
endif

ifeq ($(strip $(FEATURE_DV3_IMAGE_LOGGER)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/utils
endif


ifeq ($(DRIVERS_API), cdi)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/subtitles_fingerprints/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/blitter/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/surface/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/viewport/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/blender/include

ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/egl/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include/EGL
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include/GLES2
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/maliuiengine/mde_library/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/maliuiengine/mde_library/src/system/intel
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/dv3d/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libjpeg/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libpng/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/memman/include
endif

ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/cdi/egl/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include/EGL
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/khronos/include/GLES2
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)

endif

