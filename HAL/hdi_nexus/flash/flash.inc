
# Add our module name to the list so it can be processed later
HDI_MODULES += FLASH

# Define the path so we don't have to repeat it
FLASH_PATH = $(HDI_ROOT)/flash

# The path(s) to our includes
FLASH_INCLUDES = $(FLASH_PATH)

# The list of our source files
FLASH_SOURCES  = $(FLASH_PATH)/hdiflash.c

# The list of our defines
FLASH_DEFINES = 



