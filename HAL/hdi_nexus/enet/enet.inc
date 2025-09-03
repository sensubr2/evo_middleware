
# Add our module name to the list so it can be processed later
HDI_MODULES += ENET

# Define the path so we don't have to repeat it
ENET_PATH = $(HDI_ROOT)/enet

# The path(s) to our includes
ENET_INCLUDES = $(ENET_PATH)

# The list of our source files
ENET_SOURCES  = $(ENET_PATH)/hdienet.c

# The list of our defines
ENET_DEFINES = 


