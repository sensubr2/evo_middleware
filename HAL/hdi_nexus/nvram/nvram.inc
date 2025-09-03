
# Add our module name to the list so it can be processed later
HDI_MODULES += NVRAM

# Define the path so we don't have to repeat it
NVRAM_PATH = $(HDI_ROOT)/nvram

# The path(s) to our includes
NVRAM_INCLUDES = $(NVRAM_PATH)

# The list of our source files
NVRAM_SOURCES  = $(NVRAM_PATH)/hdinvram.c

# The list of our defines
NVRAM_DEFINES = 



