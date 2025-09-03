
# Add our module name to the list so it can be processed later
HDI_MODULES += NSK2

# Define the path so we don't have to repeat it
NSK2_PATH = $(HDI_ROOT)/nsk2/userlib

# The path(s) to our includes
NSK2_INCLUDES = $(NSK2_PATH)

# The list of our source files
NSK2_SOURCES  =  $(NSK2_PATH)/highhdi121.c
NSK2_SOURCES  += $(NSK2_PATH)/nsk2hdi_usrlib.c
NSK2_SOURCES  += $(NSK2_PATH)/nsk2hdx_usrlib.c
NSK2_SOURCES  += $(NSK2_PATH)/hdinsk2.c
NSK2_SOURCES  += $(NSK2_PATH)/nsk2ldi.c

# The list of our defines
NSK2_DEFINES = HDI4_HAS_NSK2

