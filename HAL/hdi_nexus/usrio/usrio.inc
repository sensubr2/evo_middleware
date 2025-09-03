
# Add our module name to the list so it can be processed later
HDI_MODULES += USRIO

# Define the path so we don't have to repeat it
USRIO_PATH = $(HDI_ROOT)/usrio

# The path(s) to our includes
USRIO_INCLUDES = $(USRIO_PATH)

# The list of our source files
USRIO_SOURCES += $(USRIO_PATH)/hdiusrio.c
USRIO_SOURCES += $(USRIO_PATH)/hdiusrio_priv.c

# The list of our defines
USRIO_DEFINES  = 





