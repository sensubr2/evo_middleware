
# Add our module name to the list so it can be processed later
HDI_MODULES += VIDEO

# Define the path so we don't have to repeat it
VIDEO_PATH = $(HDI_ROOT)/video

# The path(s) to our includes
VIDEO_INCLUDES = $(VIDEO_PATH)

# The list of our source files
VIDEO_SOURCES += $(VIDEO_PATH)/hdivideo.c
VIDEO_SOURCES += $(VIDEO_PATH)/hdiscart.c
VIDEO_SOURCES += $(VIDEO_PATH)/hdivideo_vbi.c
VIDEO_SOURCES += $(VIDEO_PATH)/hdivideo_hdtv.c

ifeq ($(BHDMLIB_HDCP_SUPPORT),y)
ifeq ($(BDBG_DEBUG_BUILD),1)
#VIDEO_SOURCES += $(VIDEO_PATH)/bhdmlib_hdcp_keyloader.o
else
#VIDEO_SOURCES += $(VIDEO_PATH)/bhdmlib_hdcp_keyloader_rel.o
endif
endif

# The list of our defines
ifeq ($(BHDMLIB_HDCP_SUPPORT),y)
ifeq ($(USEBCM_HDCPKEYS),y)
VIDEO_DEFINES  = USEBCM_HDCPKEYS
endif
endif


