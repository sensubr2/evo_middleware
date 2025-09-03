
# Add our module name to the list so it can be processed later
HDI_MODULES += OSD

# Define the path so we don't have to repeat it
OSD_PATH = $(HDI_ROOT)/osd

# The path(s) to our includes
OSD_INCLUDES = $(OSD_PATH)

# The list of our source files
OSD_SOURCES += $(OSD_PATH)/hdiosd.c
OSD_SOURCES += $(OSD_PATH)/hdiosd_priv.c
OSD_SOURCES += $(OSD_PATH)/hdiosd_surface.c

# The list of our defines
OSD_DEFINES = 


