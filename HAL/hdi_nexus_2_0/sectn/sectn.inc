
# Add our module name to the list so it can be processed later
HDI_MODULES += SECTN

# Define the path so we don't have to repeat it
SECTN_PATH = $(HDI_ROOT)/sectn

# The path(s) to our includes
SECTN_INCLUDES = $(SECTN_PATH)

# The list of our source files
SECTN_SOURCES  += $(SECTN_PATH)/hdisectn.c

# The list of our defines
ifeq ($(NEXUS_USE_MSGLIB), y)
SECTN_DEFINES += NEXUS_USE_MSGLIB
endif

#SECTN_DEFINES += 


