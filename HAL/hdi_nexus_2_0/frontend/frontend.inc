
# Add our module name to the list so it can be processed later
HDI_MODULES += FRONTEND

# Define the path so we don't have to repeat it
FRONTEND_PATH = $(HDI_ROOT)/frontend

# The path(s) to our includes
FRONTEND_INCLUDES = $(FRONTEND_PATH)

# The list of our source files
FRONTEND_SOURCES  = $(FRONTEND_PATH)/hdifront.c
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_cable.c
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_dttv.c
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_sat.c
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_mem.c

# Compile in different LNB chip support if the board uses
# a different LNB controller chip than the standard ISL
# part we use on the reference platform.
ifeq ($(FRONTEND_USE_LNB_A8286), 1)
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_sat_lnb_a8286.c
else
FRONTEND_SOURCES += $(FRONTEND_PATH)/hdifront_sat_lnb.c
endif

# The list of our defines
#FRONTEND_DEFINES = BRCM_3520_TUNER_FRONTEND

