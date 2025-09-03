
# Add our module name to the list so it can be processed later
HDI_MODULES += DEMUX

# Define the path so we don't have to repeat it
DEMUX_PATH = $(HDI_ROOT)/demux

# The path(s) to our includes
DEMUX_INCLUDES = $(DEMUX_PATH)

# The list of our source files
DEMUX_SOURCES  = $(DEMUX_PATH)/hdidemux.c

# The list of our defines
DEMUX_DEFINES = 



