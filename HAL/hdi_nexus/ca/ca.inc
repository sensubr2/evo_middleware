
# Add our module name to the list so it can be processed later
# Don't add CA to the list of HDI modules. It needs special handling because
# we build a CA library as a customer deliverable
HDI_MODULES += CA

# Define the path so we don't have to repeat it
CA_PATH = $(HDI_ROOT)/ca

# The path(s) to our includes
CA_INCLUDES  = $(CA_PATH)

# The list of our source files

CA_SOURCES += $(CA_PATH)/hdicaecm.c
CA_SOURCES += $(CA_PATH)/hdicaemm.c
CA_SOURCES += $(CA_PATH)/hdicasc.c
CA_SOURCES += $(CA_PATH)/hdica.c

# SVP
CA_SOURCES += $(CA_PATH)/svpldi.c

# The list of our defines
CA_DEFINES = CA_VERIFIER

CA_DEFINES += NEXUS_BUILD
 