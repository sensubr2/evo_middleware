
# Add our module name to the list so it can be processed later
HDI_MODULES += STUBS

# Define the path so we don't have to repeat it
STUBS_PATH = $(HDI_ROOT)/stubs

# The path(s) to our includes
STUBS_INCLUDES = $(STUBS_PATH)

# The list of our source files
STUBS_SOURCES += $(STUBS_PATH)/hdimisc_stubs.c

# Use vcr stub if vcr component is not installed
ifeq ($(findstring vcr,$(HDI_COMPONENTS)),)
STUBS_SOURCES += $(STUBS_PATH)/hx_vcr_stub.c
endif

# Use cable modem stub if cm component is not installed
ifeq ($(findstring cm,$(HDI_COMPONENTS)),)
STUBS_SOURCES += $(STUBS_PATH)/hdicable_stubs.c
endif

# Use modem stub if modem component is not installed
ifeq ($(findstring modem,$(HDI_COMPONENTS)),)
STUBS_SOURCES += $(STUBS_PATH)/hdimodem_stubs.c
endif

# Use enet stub if enet component is not installed
ifeq ($(findstring enet,$(HDI_COMPONENTS)),)
STUBS_SOURCES += $(STUBS_PATH)/hdienet_stubs.c
endif

# Use ci stub if ci component is not installed
ifeq ($(findstring ci,$(HDI_COMPONENTS)),)
STUBS_SOURCES += $(STUBS_PATH)/hdici_stubs.c
endif

# The list of our defines
STUBS_DEFINES  = 
