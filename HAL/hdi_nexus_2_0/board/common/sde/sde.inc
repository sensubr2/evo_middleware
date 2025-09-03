
# Add our module name to the list so it can be processed later
HDI_MODULES += SDE

# Define the path so we don't have to repeat it
SDE_PATH = $(HDI4_TOP)/board/common/sde

# The path(s) to our includes
SDE_INCLUDES = $(SDE_PATH)

# The list of our source files
SDE_SOURCES  = $(SDE_PATH)/queue.c
SDE_SOURCES += $(SDE_PATH)/sbd.c
SDE_SOURCES += $(SDE_PATH)/sdeos.c
SDE_SOURCES += $(SDE_PATH)/serial.c
SDE_SOURCES += $(SDE_PATH)/termio.c
SDE_SOURCES += $(SDE_PATH)/stackcheck.c

# The list of our defines
SDE_DEFINES  = 

