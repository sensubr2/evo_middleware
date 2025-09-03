
# Add our module name to the list so it can be processed later
HDI_MODULES += UCOS2

# Define the path so we don't have to repeat it
UCOS2_PATH = $(HDI4_TOP)/board/common/ucos

# The path(s) to our includes
UCOS2_INCLUDES  = $(UCOS2_PATH)

# The list of our source files
UCOS2_SOURCES  = $(UCOS2_PATH)/cpu_a.s
UCOS2_SOURCES += $(UCOS2_PATH)/cpu.c
UCOS2_SOURCES += $(UCOS2_PATH)/b_ucos.c
UCOS2_SOURCES += $(UCOS2_PATH)/bkni_ucos.c

# The list of our defines
UCOS2_DEFINES  = 

