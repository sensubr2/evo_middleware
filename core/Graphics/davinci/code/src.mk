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
#  Description  :  Script to define C source files for compiling graphics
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

ifeq ($(strip $(FEATURE_PROFILING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_profiling.c
endif

ifeq ($(strip $(DAVINCI_DEBUG_ENABLED)), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincidebug.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/memtracer.c
else 
ifeq ($(strip $(DAVINCI_ENABLE_CANVAS_VALIDATION)), yes)
# This is required to get animation logs in relesae mode
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincidebug.c
endif

endif
ifeq ($(strip $(DAVINCI_SHOW_FPS_COUNTER)), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/fps.c
endif

########## DRIVERS_API == cdi ########
ifeq ($(DRIVERS_API), cdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_hd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_iframedecoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_iframesurface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_stillplane.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/covertfp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_argb32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_argb32premult.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_argb4444.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_yuv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_yuv32.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd_clut8.c
ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_glcompositor.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_compositor.c
ifeq ($(strip $(FEATURE_ANDROID_PROFILE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/android_adapter.cpp
endif
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_framegrabber.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_flip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/graphicsstub.c

ifeq ($(strip $(FEATURE_ASYNC_IMAGE_DECODING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_imagedecoderTask.c
endif

endif 
########## end of DRIVERS_API == cdi ########

ifeq ($(strip $(FEATURE_ANIMAGIK)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_animagik.c
ifneq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincianimagik.c
endif
endif


COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/softwarerender.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/genutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci2d.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciapi_singleprocess.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincidecoder.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciglob.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciheap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/textrender.c



COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincise.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciwm.c
ifeq ($(strip $(FEATURE_JPEG_IMAGE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_jpeg.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_bmp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_bitmap.c
ifeq ($(strip $(FEATURE_PNGDECODE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_png.c
endif
ifeq ($(strip $(FEATURE_GIF_IMAGE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_gif.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_agif.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamic256palette.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamic256palette_sd.c

ifneq ($(PLATFORM_GRAPHICS_OSD_PIXEL_FORMAT), 8)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicdriver4444common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicaxxx4444.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicargb1555.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicargb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicargbpremult.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamic16bitcommon.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicargb32common.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamiccommon.c

ifeq ($(strip $(PLATFORM_GRAPHICS_OSD_PIXEL_FORMAT)), RGBA_4444)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/dynamicxxxa4444.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/blitterthresholdtest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/null.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/stillplane.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/decoder_mpg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_genericlist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/asyncimagedecode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davincirequest.c

ifeq ($(DRIVERS_API), cdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osdsupport.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osdrenderingmode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciapi_osdrenderingmode.c
endif
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/hdiiframe.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/window.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/hack.c

ifeq ($(DRIVERS_API), hdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/hdi.c
endif

ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/plane_gl.c
else
ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/xeglStreamPlane.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/plane.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/surfaceplane.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/colorplane.c
endif
ifeq ($(DRIVERS_API), hdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/hdi_plane.c
endif

ifeq ($(DRIVERS_API), cdi)
ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_plane_gl.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_plane.c
endif
endif


#GRAPHICS_SYNC_REFRESH_FLIP_MODEL-This would be defined in graphics makefile 
ifeq ($(strip $(GRAPHICS_SYNC_REFRESH_FLIP_MODEL)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/osdflip.c
endif
# For Iframe caching on CDI platform
ifdef PLATFORM_GRAPHICS_IFRAME_CACHE_SIZE
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinciheapcache.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/iframecachemgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/cdi_iframecache.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci/code/davinci_canvascache.c

ifeq ($(strip $(GRAPHICS_CANVAS_DUMP)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)Test/FunctionalTest/CanvasDump/canvasdump.c
endif

###################
# End of Makefile #
###################




