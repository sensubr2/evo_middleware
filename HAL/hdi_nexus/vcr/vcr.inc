
# Add our module name to the list so it can be processed later
HDI_MODULES += VCR

# Define the path so we don't have to repeat it
VCR_PATH = $(HDI_ROOT)/vcr

# The path(s) to our includes
VCR_INCLUDES = $(VCR_PATH)

# The list of our source files
VCR_SOURCES  = 	$(VCR_PATH)/hx_vcr.c
VCR_SOURCES	 +=	$(VCR_PATH)/hx_vcr_priv.c
VCR_SOURCES	 +=	$(VCR_PATH)/balvcr.c

# The list of our defines
VCR_DEFINES = 



 