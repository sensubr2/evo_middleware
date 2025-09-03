
# Add our module name to the list so it can be processed later
HDI_MODULES += BASE

# Define the path so we don't have to repeat it
BASE_PATH = $(HDI_ROOT)/base

# The path(s) to our includes
BASE_INCLUDES = $(BASE_PATH)

# The list of our source files
BASE_SOURCES  = $(BASE_PATH)/hdidrive.c
#BASE_SOURCES += $(BASE_PATH)/diagout.c
BASE_SOURCES += $(BASE_PATH)/hdisys.c
BASE_SOURCES += $(BASE_PATH)/ntimer.c
BASE_SOURCES += $(BASE_PATH)/qchdi.c
BASE_SOURCES += $(BASE_PATH)/bcmastm.c

# The list of our defines
BASE_DEFINES = 


