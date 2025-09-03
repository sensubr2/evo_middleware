
# Add our module name to the list so it can be processed later
HDI_MODULES += OS

# Define the path so we don't have to repeat it
OS_PATH = $(RPC_PATH)/os

# The path(s) to our includes
OS_INCLUDES  = $(OS_PATH)

# The list of our source files
OS_SOURCES  = $(OS_PATH)/ucos_os.c

# The list of our defines
OS_DEFINES  = 
