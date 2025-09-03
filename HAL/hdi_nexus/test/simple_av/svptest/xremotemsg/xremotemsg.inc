
# Add our module name to the list so it can be processed later
HDI_MODULES += XREMOTEMSG

# Define the path so we don't have to repeat it
XREMOTEMSG_PATH = $(RPC_PATH)/xremotemsg

# The path(s) to our includes
XREMOTEMSG_INCLUDES  = $(XREMOTEMSG_PATH)

# The list of our source files
XREMOTEMSG_SOURCES  = $(XREMOTEMSG_PATH)/XCom.c
XREMOTEMSG_SOURCES += $(XREMOTEMSG_PATH)/XComRcv.c
XREMOTEMSG_SOURCES += $(XREMOTEMSG_PATH)/XComSend.c
XREMOTEMSG_SOURCES += $(XREMOTEMSG_PATH)/XRemoteMsg.c

# The list of our defines
XREMOTEMSG_DEFINES  = 
