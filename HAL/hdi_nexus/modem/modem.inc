

# Add our module name to the list so it can be processed later
HDI_MODULES += MODEM

# Define the path so we don't have to repeat it
MODEM_PATH = $(HDI_ROOT)/modem

# The path(s) to our includes
MODEM_INCLUDES = $(MODEM_PATH)

# The list of our source files
MODEM_SOURCES  = $(MODEM_PATH)/hdimodem.c

# The list of our defines
MODEM_DEFINES  = 

