
# Add our module name to the list so it can be processed later
HDI_MODULES += CORE_FAKED

# Define the path so we don't have to repeat it
CORE_FAKED_PATH = $(HDI_ROOT)/core_faked

# The path(s) to our includes
CORE_FAKED_INCLUDES  = $(CORE_FAKED_PATH)

# The list of our source files
#CORE_FAKED_SOURCES  = $(CORE_FAKED_PATH)/core_faked.c
CORE_FAKED_SOURCES  = $(CORE_FAKED_PATH)/core_faked_audio.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_cable.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_demux.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_driver.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_front.c


CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_modem.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_nvram.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_osd.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_rs232.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_sectn.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_ucos.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_video.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_xt.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_ci.c
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_usb.c

ifneq ($(NO_CORE_FAKED_HARM), Y) 
CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/core_faked_harm.c
endif

# If ICAM support is turned on but we are not compiling with the test app. 
# then we need to include stub version of these HALHDI calls.
ifeq ($(ICAM_SUPPORT), y)
	ifneq ($(DO_SVPTEST), y)
	CORE_FAKED_SOURCES += $(CORE_FAKED_PATH)/halhdi_faked.c
	endif
endif

# The list of our defines
CORE_FAKED_DEFINES  = 
